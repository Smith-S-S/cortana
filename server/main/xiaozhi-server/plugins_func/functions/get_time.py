from datetime import datetime
import cnlunar
from plugins_func.register import register_function, ToolType, ActionResponse, Action

get_lunar_function_desc = {
    "type": "function",
    "function": {
        "name": "get_lunar",
        "description": (
            "Used for getting lunar/almanac and yellow calendar information for specific dates. "
            "Users can specify query content, such as: lunar date, Heavenly Stems and Earthly Branches, solar terms, zodiac signs, constellations, Bazi (eight characters), auspicious/inauspicious activities, etc. "
            "If no query content is specified, it defaults to querying the Stem-Branch year and lunar date. "
            "For basic queries like 'what is the lunar date today' or 'today's lunar date', please use information from the context directly; do not call this tool."
        ),
        "parameters": {
            "type": "object",
            "properties": {
                "date": {
                    "type": "string",
                    "description": "The date to query, in YYYY-MM-DD format, e.g., 2024-01-01. If not provided, the current date is used",
                },
                "query": {
                    "type": "string",
                    "description": "The content to query, e.g., lunar date, Heavenly Stems and Earthly Branches, festivals, solar terms, zodiac, constellation, Bazi, auspicious/inauspicious activities, etc.",
                },
            },
            "required": [],
        },
    },
}


@register_function("get_lunar", get_lunar_function_desc, ToolType.WAIT)
def get_lunar(date=None, query=None):
    """
    Used to get the current lunar/almanac, and yellow calendar information such as Heavenly Stems and Earthly Branches, solar terms, zodiac, constellation, Bazi, auspicious/inauspicious activities, etc.
    """
    from core.utils.cache.manager import cache_manager, CacheType

    # If date parameter is provided, use specified date; otherwise use current date
    if date:
        try:
            now = datetime.strptime(date, "%Y-%m-%d")
        except ValueError:
            return ActionResponse(
                Action.REQLLM,
                "Date format error, please use YYYY-MM-DD format, e.g., 2024-01-01",
                None,
            )
    else:
        now = datetime.now()

    current_date = now.strftime("%Y-%m-%d")

    # If query is None, use default text
    if query is None:
        query = "default query for Stem-Branch year and lunar date"

    # Try to get lunar info from cache
    lunar_cache_key = f"lunar_info_{current_date}"
    cached_lunar_info = cache_manager.get(CacheType.LUNAR, lunar_cache_key)
    if cached_lunar_info:
        return ActionResponse(Action.REQLLM, cached_lunar_info, None)

    response_text = f"Respond to user's query based on the following info, providing details related to {query}:\n"

    lunar = cnlunar.Lunar(now, godType="8char")
    response_text += (
        "Lunar Information:\n"
        "%s Year %s %s\n" % (lunar.lunarYearCn, lunar.lunarMonthCn[:-1], lunar.lunarDayCn)
        + "Stem-Branch: %s Year %s Month %s Day\n" % (lunar.year8Char, lunar.month8Char, lunar.day8Char)
        + "Zodiac: %s\n" % (lunar.chineseYearZodiac)
        + "Bazi: %s\n"
        % (
            " ".join(
                [lunar.year8Char, lunar.month8Char, lunar.day8Char, lunar.twohour8Char]
            )
        )
        + "Today's Festivals: %s\n"
        % (
            ",".join(
                filter(
                    None,
                    (
                        lunar.get_legalHolidays(),
                        lunar.get_otherHolidays(),
                        lunar.get_otherLunarHolidays(),
                    ),
                )
            )
        )
        + "Today's Solar Term: %s\n" % (lunar.todaySolarTerms)
        + "Next Solar Term: %s %s Year %s Month %s Day\n"
        % (
            lunar.nextSolarTerm,
            lunar.nextSolarTermYear,
            lunar.nextSolarTermDate[0],
            lunar.nextSolarTermDate[1],
        )
        + "This Year's Solar Term Table: %s\n"
        % (
            ", ".join(
                [
                    f"{term}(Month {date[0]} Day {date[1]})"
                    for term, date in lunar.thisYearSolarTermsDic.items()
                ]
            )
        )
        + "Zodiac Clash: %s\n" % (lunar.chineseZodiacClash)
        + "Constellation: %s\n" % (lunar.starZodiac)
        + "Na Yin: %s\n" % lunar.get_nayin()
        + "Pengzu's hundred taboos: %s\n" % (lunar.get_pengTaboo(delimit=", "))
        + "Duty: %s Office\n" % lunar.get_today12DayOfficer()[0]
        + "Duty God: %s(%s)\n"
        % (lunar.get_today12DayOfficer()[1], lunar.get_today12DayOfficer()[2])
        + "28 Mansions: %s\n" % lunar.get_the28Stars()
        + "Lucky God Direction: %s\n" % " ".join(lunar.get_luckyGodsDirection())
        + "Today's Fetal God: %s\n" % lunar.get_fetalGod()
        + "Auspicious: %s\n" % ", ".join(lunar.goodThing[:10])
        + "Inauspicious: %s\n" % ", ".join(lunar.badThing[:10])
        + "(Defaults to returning Stem-Branch year and lunar date; only returns auspicious/inauspicious info if specifically requested)"
    )

    # Cache lunar info
    cache_manager.set(CacheType.LUNAR, lunar_cache_key, response_text)

    return ActionResponse(Action.REQLLM, response_text, None)
