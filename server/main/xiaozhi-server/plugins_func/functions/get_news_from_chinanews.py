import random
import requests
import xml.etree.ElementTree as ET
from bs4 import BeautifulSoup
from config.logger import setup_logging
from plugins_func.register import register_function, ToolType, ActionResponse, Action
from typing import TYPE_CHECKING

if TYPE_CHECKING:
    from core.connection import ConnectionHandler


TAG = __name__
logger = setup_logging()

GET_NEWS_FROM_CHINANEWS_FUNCTION_DESC = {
    "type": "function",
    "function": {
        "name": "get_news_from_chinanews",
        "description": (
            "Get the latest news and randomly select one for broadcasting. "
            "Users can specify news categories such as society, technology, international, etc. "
            "Defaults to society news if not specified. "
            "Users can also request detailed content."
        ),
        "parameters": {
            "type": "object",
            "properties": {
                "category": {
                    "type": "string",
                    "description": "News category, e.g., society, technology, international. Optional; defaults to society if not provided.",
                },
                "detail": {
                    "type": "boolean",
                    "description": "Whether to get detailed content, defaults to false. If true, gets the detailed content of the previous news item.",
                },
                "lang": {
                    "type": "string",
                    "description": "The language code used by the user, e.g., zh_CN/zh_HK/en_US/ja_JP, defaults to zh_CN.",
                },
            },
            "required": ["lang"],
        },
    },
}


def fetch_news_from_rss(rss_url):
    """Get news list from RSS source"""
    try:
        response = requests.get(rss_url)
        response.raise_for_status()

        # Parse XML
        root = ET.fromstring(response.content)

        # Find all item elements (news entries)
        news_items = []
        for item in root.findall(".//item"):
            title = (
                item.find("title").text if item.find("title") is not None else "No Title"
            )
            link = item.find("link").text if item.find("link") is not None else "#"
            description = (
                item.find("description").text
                if item.find("description") is not None
                else "No Description"
            )
            pubDate = (
                item.find("pubDate").text
                if item.find("pubDate") is not None
                else "Unknown Time"
            )

            news_items.append(
                {
                    "title": title,
                    "link": link,
                    "description": description,
                    "pubDate": pubDate,
                }
            )

        return news_items
    except Exception as e:
        logger.bind(tag=TAG).error(f"Failed to get RSS news: {e}")
        return []


def fetch_news_detail(url):
    """Get news detail page content and summarize"""
    try:
        response = requests.get(url)
        response.raise_for_status()

        soup = BeautifulSoup(response.content, "html.parser")

        # Try to extract main content body
        content_div = soup.select_one(
            ".content_desc, .content, article, .article-content"
        )
        if content_div:
            paragraphs = content_div.find_all("p")
            content = "\n".join(
                [p.get_text().strip() for p in paragraphs if p.get_text().strip()]
            )
            return content
        else:
            # If no specific area found, try all paragraphs
            paragraphs = soup.find_all("p")
            content = "\n".join(
                [p.get_text().strip() for p in paragraphs if p.get_text().strip()]
            )
            return content[:2000]  # Limit length
    except Exception as e:
        logger.bind(tag=TAG).error(f"Failed to get news detail: {e}")
        return "Unable to fetch detailed content"


def map_category(category_text):
    """Map user input category to key in config"""
    if not category_text:
        return None

    # Category mapping dictionary
    category_map = {
        "society": "society_rss_url",
        "world": "world_rss_url",
        "international": "world_rss_url",
        "finance": "finance_rss_url",
        "economy": "finance_rss_url",
    }

    # Normalize input
    normalized_category = category_text.lower().strip()

    # Return mapped key or original input if no match
    return category_map.get(normalized_category, category_text)


@register_function(
    "get_news_from_chinanews",
    GET_NEWS_FROM_CHINANEWS_FUNCTION_DESC,
    ToolType.SYSTEM_CTL,
)
def get_news_from_chinanews(
    conn: "ConnectionHandler",
    category: str = None,
    detail: bool = False,
    lang: str = "zh_CN",
):
    """Get news and randomly select one for broadcasting, or get the detail of the previous one"""
    try:
        # If detail is True, get detailed content of previous news
        if detail:
            if (
                not hasattr(conn, "last_news_link")
                or not conn.last_news_link
                or "link" not in conn.last_news_link
            ):
                return ActionResponse(
                    Action.REQLLM,
                    "Sorry, I couldn't find any recently queried news. Please get a news item first.",
                    None,
                )

            link = conn.last_news_link.get("link")
            title = conn.last_news_link.get("title", "Unknown Title")

            if link == "#":
                return ActionResponse(
                    Action.REQLLM, "Sorry, this news item has no available link for detailed content.", None
                )

            logger.bind(tag=TAG).debug(f"Fetching news detail: {title}, URL={link}")

            # Fetch news detail
            detail_content = fetch_news_detail(link)

            if not detail_content or detail_content == "Unable to fetch detailed content":
                return ActionResponse(
                    Action.REQLLM,
                    f"Sorry, I was unable to get the detailed content for '{title}'. The link may have expired or the website structure has changed.",
                    None,
                )

            # Build detail report for LLM
            detail_report = (
                f"Respond to the user's news detail query in {lang} based on the following data:\n\n"
                f"News Title: {title}\n"
                f"Detailed Content: {detail_content}\n\n"
                f"(Please summarize the above news content, extract key information, and broadcast it to the user in a natural, fluent way. "
                f"Do not mention that this is a summary; tell it like a complete news story.)"
            )

            return ActionResponse(Action.REQLLM, detail_report, None)

        # Otherwise, fetch news list and select one randomly
        # Get RSS URL from config
        rss_config = conn.config.get("plugins", {}).get("get_news_from_chinanews", {})
        default_rss_url = rss_config.get(
            "default_rss_url", "https://www.chinanews.com.cn/rss/society.xml"
        )

        # Map user input category to config key
        mapped_category = map_category(category)

        # Try to get corresponding URL from config if category is provided
        rss_url = default_rss_url
        if mapped_category and mapped_category in rss_config:
            rss_url = rss_config[mapped_category]

        logger.bind(tag=TAG).info(
            f"Fetching news: Original category={category}, Mapped category={mapped_category}, URL={rss_url}"
        )

        # Fetch news list
        news_items = fetch_news_from_rss(rss_url)

        if not news_items:
            return ActionResponse(
                Action.REQLLM, "Sorry, I couldn't retrieve any news information. Please try again later.", None
            )

        # Select a news item randomly
        selected_news = random.choice(news_items)

        # Save current news link to connection object for subsequent detail query
        if not hasattr(conn, "last_news_link"):
            conn.last_news_link = {}
        conn.last_news_link = {
            "link": selected_news.get("link", "#"),
            "title": selected_news.get("title", "Unknown Title"),
        }

        # Build news report for LLM
        news_report = (
            f"Respond to the user's news query in {lang} based on the following data:\n\n"
            f"News Title: {selected_news['title']}\n"
            f"Release Time: {selected_news['pubDate']}\n"
            f"News Content: {selected_news['description']}\n"
            f"(Please broadcast this news to the user in a natural, fluent way. You can summarize appropriately. "
            f"Just read the news directly without extra fluff. "
            f"If the user asks for more details, tell them they can say 'tell me more about this news'.)"
        )

        return ActionResponse(Action.REQLLM, news_report, None)

    except Exception as e:
        logger.bind(tag=TAG).error(f"Error fetching news: {e}")
        return ActionResponse(
            Action.REQLLM, "Sorry, an error occurred while fetching the news. Please try again later.", None
        )
