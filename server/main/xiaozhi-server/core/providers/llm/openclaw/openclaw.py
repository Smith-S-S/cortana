from core.providers.llm.openai.openai import LLMProvider as OpenAIProvider

class LLMProvider(OpenAIProvider):
    def __init__(self, config):
        # OpenClaw typically uses an OpenAI-compatible gateway.
        # We ensure the base_url and other settings are correctly passed to the OpenAI client inherited from OpenAIProvider.
        super().__init__(config)
