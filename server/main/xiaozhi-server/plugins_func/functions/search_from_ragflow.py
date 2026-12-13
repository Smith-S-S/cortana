import requests
import sys
from config.logger import setup_logging
from plugins_func.register import register_function, ToolType, ActionResponse, Action
from typing import TYPE_CHECKING

if TYPE_CHECKING:
    from core.connection import ConnectionHandler

TAG = __name__
logger = setup_logging()

# Define basic function description template
SEARCH_FROM_RAGFLOW_FUNCTION_DESC = {
    "type": "function",
    "function": {
        "name": "search_from_ragflow",
        "description": "Query information from the knowledge base",
        "parameters": {
            "type": "object",
            "properties": {"question": {"type": "string", "description": "The question to query"}},
            "required": ["question"],
        },
    },
}


@register_function(
    "search_from_ragflow", SEARCH_FROM_RAGFLOW_FUNCTION_DESC, ToolType.SYSTEM_CTL
)
def search_from_ragflow(conn: "ConnectionHandler", question=None):
    if question and isinstance(question, str):
        pass
    else:
        question = str(question) if question is not None else ""

    ragflow_config = conn.config.get("plugins", {}).get("search_from_ragflow", {})
    base_url = ragflow_config.get("base_url", "")
    api_key = ragflow_config.get("api_key", "")
    dataset_ids = ragflow_config.get("dataset_ids", [])

    url = base_url + "/api/v1/retrieval"
    headers = {"Authorization": f"Bearer {api_key}", "Content-Type": "application/json"}

    payload = {"question": question, "dataset_ids": dataset_ids}

    try:
        response = requests.post(
            url,
            json=payload,
            headers=headers,
            timeout=5,
            verify=False,
        )

        response.encoding = "utf-8"
        response.raise_for_status()

        response_text = response.text
        import json

        result = json.loads(response_text)

        if result.get("code") != 0:
            error_detail = result.get("error", {}).get("detail", "Unknown error")
            error_message = result.get("error", {}).get("message", "")
            error_code = result.get("code", "")

            logger.bind(tag=TAG).error(
                f"RAGFlow API call failed, code: {error_code}, detail: {error_detail}, full response: {result}"
            )

            error_response = f"RAG interface returned an exception (code: {error_code})"

            if error_message:
                error_response += f": {error_message}"
            if error_detail:
                error_response += f"\nDetail: {error_detail}"

            return ActionResponse(Action.RESPONSE, None, error_response)

        chunks = result.get("data", {}).get("chunks", [])
        contents = []
        for chunk in chunks:
            content = chunk.get("content", "")
            if content:
                if isinstance(content, str):
                    contents.append(content)
                elif isinstance(content, bytes):
                    contents.append(content.decode("utf-8", errors="replace"))
                else:
                    contents.append(str(content))

        if contents:
            context_text = f"# Knowledge base results for the question [{question}]:\n"
            context_text += "```\n\n\n".join(contents[:5])
            context_text += "\n```"
        else:
            context_text = "No relevant information found in the knowledge base according to the query results."
        return ActionResponse(Action.REQLLM, context_text, None)

    except requests.exceptions.RequestException as e:
        error_type = type(e).__name__
        logger.bind(tag=TAG).error(
            f"RAGflow network request failed, type: {error_type}, detail: {str(e)}"
        )

        if isinstance(e, requests.exceptions.ConnectTimeout):
            error_response = "RAG interface connection timeout (5 seconds)"
            error_response += "\nPossible cause: RAGflow service is not started or network connection issue"
            error_response += "\nSolution: Please check RAGflow service status and network connection"

        elif isinstance(e, requests.exceptions.ConnectionError):
            error_response = "Unable to connect to RAG interface"
            error_response += "\nPossible cause: RAGflow service address is incorrect or the service is not running"
            error_response += "\nSolution: Please check RAGflow service address configuration and service status"

        elif isinstance(e, requests.exceptions.Timeout):
            error_response = "RAG interface request timeout"
            error_response += "\nPossible cause: RAGflow service response is slow or network delay"
            error_response += "\nSolution: Please try again later or check RAGflow service performance"

        elif isinstance(e, requests.exceptions.HTTPError):
            if hasattr(e.response, "status_code"):
                status_code = e.response.status_code
                error_response = f"RAG interface HTTP error (status code: {status_code})"

                try:
                    error_detail = e.response.json().get("error", {}).get("message", "")
                    if error_detail:
                        error_response += f"\nError detail: {error_detail}"
                except:
                    pass
            else:
                error_response = f"RAG interface HTTP exception: {str(e)}"

        else:
            error_response = f"RAG interface network exception ({error_type}): {str(e)}"

        return ActionResponse(Action.RESPONSE, None, error_response)

    except Exception as e:
        error_type = type(e).__name__
        logger.bind(tag=TAG).error(
            f"RAGflow handling exception, type: {error_type}, detail: {str(e)}"
        )

        error_response = f"RAG interface handling exception ({error_type}): {str(e)}"
        return ActionResponse(Action.RESPONSE, None, error_response)
