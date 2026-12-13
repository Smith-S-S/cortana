import random
import requests
import json
from config.logger import setup_logging
from plugins_func.register import register_function, ToolType, ActionResponse, Action
from markitdown import MarkItDown
from typing import TYPE_CHECKING

if TYPE_CHECKING:
    from core.connection import ConnectionHandler


TAG = __name__
logger = setup_logging()

CHANNEL_MAP = {
    "V2EX": "v2ex-share",
    "Zhihu": "zhihu",
    "Weibo": "weibo",
    "Zaobao": "zaobao",
    "Coolapk": "coolapk",
    "MKTNews": "mktnews-flash",
    "WallStreetCN": "wallstreetcn-quick",
    "36Kr": "36kr-quick",
    "Douyin": "douyin",
    "TikTok": "douyin",
    "Hupu": "hupu",
    "Tieba": "tieba",
    "Toutiao": "toutiao",
    "ITHome": "ithome",
    "ThePaper": "thepaper",
    "Sputnik": "sputniknewscn",
    "CankaoXiaoxi": "cankaoxiaoxi",
    "PcBeta": "pcbeta-windows11",
    "CLS": "cls-depth",
    "Xueqiu": "xueqiu-hotstock",
    "Gelonghui": "gelonghui",
    "Fastbull": "fastbull-express",
    "Solidot": "solidot",
    "HackerNews": "hackernews",
    "ProductHunt": "producthunt",
    "Github": "github-trending-today",
    "Bilibili": "bilibili-hot-search",
    "Kuaishou": "kuaishou",
    "Kaopu": "kaopu",
    "Jin10": "jin10",
    "Baidu": "baidu",
    "Nowcoder": "nowcoder",
    "Sspai": "sspai",
    "Juejin": "juejin",
    "iFeng": "ifeng",
    "Chongbuluo": "chongbuluo-latest",
}


# Default news sources used if none specified in config
DEFAULT_NEWS_SOURCES = "ThePaper;Baidu;CLS"


def get_news_sources_from_config(conn):
    """Get news source string from config"""
    try:
        # Try to get news sources from plugin config
        if (
            conn.config.get("plugins")
            and conn.config["plugins"].get("get_news_from_newsnow")
            and conn.config["plugins"]["get_news_from_newsnow"].get("news_sources")
        ):
            # Get news sources string from config
            news_sources_config = conn.config["plugins"]["get_news_from_newsnow"][
                "news_sources"
            ]

            if isinstance(news_sources_config, str) and news_sources_config.strip():
                logger.bind(tag=TAG).debug(f"Using configured news sources: {news_sources_config}")
                return news_sources_config
            else:
                logger.bind(tag=TAG).warning("News sources config is empty or invalid format, using default")
        else:
            logger.bind(tag=TAG).debug("No news sources config found, using default")

        return DEFAULT_NEWS_SOURCES

    except Exception as e:
        logger.bind(tag=TAG).error(f"Failed to get news sources config: {e}, using default")
        return DEFAULT_NEWS_SOURCES


# Get all available news source names from CHANNEL_MAP
available_sources = list(CHANNEL_MAP.keys())
example_sources_str = "、".join(available_sources)

GET_NEWS_FROM_NEWSNOW_FUNCTION_DESC = {
    "type": "function",
    "function": {
        "name": "get_news_from_newsnow",
        "description": (
            "Get the latest news and randomly select one for broadcasting. "
            f"Users can choose different news sources, standard names are: {example_sources_str}. "
            "For example, if a user asks for 'Baidu News', it means 'Baidu Hot Search'. Defaults to 'The Paper' if not specified. "
            "Users can also request detailed content."
        ),
        "parameters": {
            "type": "object",
            "properties": {
                "source": {
                    "type": "string",
                    "description": f"The standard name of the news source, e.g., {example_sources_str}. Optional; defaults to your main sources if not provided.",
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


def fetch_news_from_api(conn: "ConnectionHandler", source="thepaper"):
    """Get news list from API"""
    try:
        api_url = f"https://newsnow.busiyi.world/api/s?id={source}"

        news_config = conn.config.get("plugins", {}).get("get_news_from_newsnow", {})
        if news_config.get("url"):
            api_url = news_config["url"] + source

        headers = {"User-Agent": "Mozilla/5.0"}
        response = requests.get(api_url, headers=headers, timeout=10)
        response.raise_for_status()

        data = response.json()

        if "items" in data:
            return data["items"]
        else:
            logger.bind(tag=TAG).error(f"Invalid API response format for news: {data}")
            return []

    except Exception as e:
        logger.bind(tag=TAG).error(f"Failed to fetch news from API: {e}")
        return []


def fetch_news_detail(url):
    """Fetch news detail page content and clean HTML using MarkItDown"""
    try:
        headers = {"User-Agent": "Mozilla/5.0"}
        response = requests.get(url, headers=headers, timeout=10)
        response.raise_for_status()

        # Clean HTML content using MarkItDown
        md = MarkItDown(enable_plugins=False)
        result = md.convert(response)

        # Get cleaned text content
        clean_text = result.text_content

        # If cleaned content is empty, return hint
        if not clean_text or len(clean_text.strip()) == 0:
            logger.bind(tag=TAG).warning(f"Cleaned news content is empty: {url}")
            return "Unable to parse news detail content, possibly due to special website structure or restricted content."

        return clean_text
    except Exception as e:
        logger.bind(tag=TAG).error(f"Failed to fetch news detail: {e}")
        return "Unable to fetch detailed content"


@register_function(
    "get_news_from_newsnow",
    GET_NEWS_FROM_NEWSNOW_FUNCTION_DESC,
    ToolType.SYSTEM_CTL,
)
def get_news_from_newsnow(
    conn: "ConnectionHandler",
    source: str = "ThePaper",
    detail: bool = False,
    lang: str = "zh_CN",
):
    """Get news and randomly select one for broadcasting, or get the detail of the previous one"""
    try:
        # Get currently configured news sources
        news_sources = get_news_sources_from_config(conn)

        # Handle detail parameter as boolean
        detail = str(detail).lower() == "true"
        if detail:
            if (
                not hasattr(conn, "last_newsnow_link")
                or not conn.last_newsnow_link
                or "url" not in conn.last_newsnow_link
            ):
                return ActionResponse(
                    Action.REQLLM,
                    "Sorry, I couldn't find any recently queried news. Please get a news item first.",
                    None,
                )

            url = conn.last_newsnow_link.get("url")
            title = conn.last_newsnow_link.get("title", "Unknown Title")
            source_id = conn.last_newsnow_link.get("source_id", "thepaper")
            source_name = CHANNEL_MAP.get(source_id, "Unknown Source")

            if not url or url == "#":
                return ActionResponse(
                    Action.REQLLM, "Sorry, this news item has no available link for detailed content.", None
                )

            logger.bind(tag=TAG).debug(
                f"Fetching news detail: {title}, Source: {source_name}, URL={url}"
            )

            # Fetch news detail
            detail_content = fetch_news_detail(url)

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
        # Map input name to internal ID
        english_source_id = CHANNEL_MAP.get(source)

        # If it's a list of sources in config, check visibility
        news_sources_list = [
            name.strip() for name in news_sources.split(";") if name.strip()
        ]
        
        # If source not found in map, or not explicitly in sources but we want to be flexible:
        if not english_source_id:
            # Try to match source flexibly Case-Insensitive
            for key, val in CHANNEL_MAP.items():
                if source.lower() == key.lower():
                    english_source_id = val
                    break

        if not english_source_id:
            logger.bind(tag=TAG).warning(f"Invalid news source: {source}, using default 'The Paper'")
            english_source_id = "thepaper"
            source = "The Paper"

        logger.bind(tag=TAG).info(f"Fetching news: Source={source}({english_source_id})")

        # Fetch news list
        news_items = fetch_news_from_api(conn, english_source_id)

        if not news_items:
            return ActionResponse(
                Action.REQLLM,
                f"Sorry, I couldn't retrieve news from {source}. Please try again later or try another source.",
                None,
            )

        # Select a news item randomly
        selected_news = random.choice(news_items)

        # Save current news link to connection object for subsequent detail query
        if not hasattr(conn, "last_newsnow_link"):
            conn.last_newsnow_link = {}
        conn.last_newsnow_link = {
            "url": selected_news.get("url", "#"),
            "title": selected_news.get("title", "Unknown Title"),
            "source_id": english_source_id,
        }

        # Build news report for LLM
        news_report = (
            f"Respond to the user's news query in {lang} based on the following data:\n\n"
            f"News Title: {selected_news['title']}\n"
            f"(Please broadcast this news title to the user in a natural, fluent way. "
            f"Hint that the user can ask for details to get more content.)"
        )

        return ActionResponse(Action.REQLLM, news_report, None)

    except Exception as e:
        logger.bind(tag=TAG).error(f"Error fetching news: {e}")
        return ActionResponse(
            Action.REQLLM, "Sorry, an error occurred while fetching the news. Please try again later.", None
        )
