#include "utils/Time.hpp"

#include "utils/String.hpp"

#include <fmt/format.h>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace rss::util
{
    namespace
    {
        [[nodiscard]] bool IsAsciiDigit(char ch) noexcept
        {
            const auto c = static_cast<unsigned char>(ch);
            return c >= '0' && c <= '9';
        }

        [[nodiscard]] bool IsAsciiSpace(char ch) noexcept
        {
            const auto c = static_cast<unsigned char>(ch);
            return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
        }

        [[nodiscard]] std::optional<int> ParseDigits(std::string_view s) noexcept
        {
            if (s.empty() || s.size() > 9)
            {
                return std::nullopt;
            }
            int value = 0;
            for (char ch : s)
            {
                if (!IsAsciiDigit(ch))
                {
                    return std::nullopt;
                }
                value = value * 10 + static_cast<int>(ch - '0');
            }
            return value;
        }

        [[nodiscard]] std::optional<unsigned> ParseMonthAbbrev(std::string_view token)
        {
            const std::string lower = ToLower(token);
            if (lower == "jan") return 1U;
            if (lower == "feb") return 2U;
            if (lower == "mar") return 3U;
            if (lower == "apr") return 4U;
            if (lower == "may") return 5U;
            if (lower == "jun") return 6U;
            if (lower == "jul") return 7U;
            if (lower == "aug") return 8U;
            if (lower == "sep") return 9U;
            if (lower == "oct") return 10U;
            if (lower == "nov") return 11U;
            if (lower == "dec") return 12U;
            return std::nullopt;
        }

        [[nodiscard]] std::optional<int> ParseTimezoneOffsetMinutes(std::string_view tz)
        {
            if (tz.empty())
            {
                return 0;
            }
            if ((tz[0] == '+' || tz[0] == '-') && (tz.size() == 5 || (tz.size() == 6 && tz[3] == ':')))
            {
                const int sign = (tz[0] == '-') ? -1 : 1;
                const auto hh = ParseDigits(tz.substr(1, 2));
                const auto mm = ParseDigits(tz.substr(tz.size() == 6 ? 4 : 3, 2));
                if (!hh || !mm || *hh > 23 || *mm > 59)
                {
                    return std::nullopt;
                }
                return sign * (*hh * 60 + *mm);
            }

            const std::string lower = ToLower(tz);
            if (lower == "gmt" || lower == "ut" || lower == "utc" || lower == "z") return 0;
            if (lower == "est") return -300;
            if (lower == "edt") return -240;
            if (lower == "cst") return -360;
            if (lower == "cdt") return -300;
            if (lower == "mst") return -420;
            if (lower == "mdt") return -360;
            if (lower == "pst") return -480;
            if (lower == "pdt") return -420;
            return std::nullopt;
        }

        [[nodiscard]] Result<TimePoint> BuildTimePoint(int year, unsigned month, unsigned day,
                                                       int hour, int minute, int second,
                                                       int tz_offset_minutes)
        {
            const std::chrono::year_month_day ymd{
                std::chrono::year{year},
                std::chrono::month{month},
                std::chrono::day{day}
            };
            if (!ymd.ok())
            {
                return MakeError(ErrorCode::Parse, "invalid calendar date");
            }
            if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59)
            {
                return MakeError(ErrorCode::Parse, "invalid time of day");
            }
            const auto utc_seconds = std::chrono::sys_days{ymd}
                + std::chrono::hours{hour}
                + std::chrono::minutes{minute}
                + std::chrono::seconds{second}
                - std::chrono::minutes{tz_offset_minutes};
            return std::chrono::time_point_cast<std::chrono::seconds>(utc_seconds);
        }

        [[nodiscard]] Result<TimePoint> ParseIso8601Lenient(std::string_view s)
        {
            // Expected: YYYY-MM-DD[T| ]HH:MM[:SS][.frac][Z|±HH:MM|±HHMM]
            if (s.size() < 16 || s[4] != '-' || s[7] != '-'
                || (s[10] != 'T' && s[10] != 't' && s[10] != ' '))
            {
                return MakeError(ErrorCode::Parse, "not an ISO-8601 timestamp");
            }
            const auto year = ParseDigits(s.substr(0, 4));
            const auto month = ParseDigits(s.substr(5, 2));
            const auto day = ParseDigits(s.substr(8, 2));
            const auto hour = ParseDigits(s.substr(11, 2));
            if (s[13] != ':')
            {
                return MakeError(ErrorCode::Parse, "invalid ISO-8601 time separator");
            }
            const auto minute = ParseDigits(s.substr(14, 2));
            if (!year || !month || !day || !hour || !minute)
            {
                return MakeError(ErrorCode::Parse, "invalid ISO-8601 date/time digits");
            }

            std::size_t pos = 16;
            int second = 0;
            if (pos < s.size() && s[pos] == ':')
            {
                if (pos + 3 > s.size())
                {
                    return MakeError(ErrorCode::Parse, "truncated ISO-8601 seconds");
                }
                const auto parsed_sec = ParseDigits(s.substr(pos + 1, 2));
                if (!parsed_sec)
                {
                    return MakeError(ErrorCode::Parse, "invalid ISO-8601 seconds");
                }
                second = *parsed_sec;
                pos += 3;
            }

            // Ignore optional fractional seconds.
            if (pos < s.size() && s[pos] == '.')
            {
                ++pos;
                const std::size_t frac_start = pos;
                while (pos < s.size() && IsAsciiDigit(s[pos]))
                {
                    ++pos;
                }
                if (pos == frac_start)
                {
                    return MakeError(ErrorCode::Parse, "invalid ISO-8601 fractional seconds");
                }
            }

            const std::string_view tz_part = Trim(s.substr(pos));
            const auto tz_offset = ParseTimezoneOffsetMinutes(tz_part);
            if (!tz_offset)
            {
                return MakeError(ErrorCode::Parse, "invalid ISO-8601 timezone offset");
            }

            return BuildTimePoint(*year,
                                  static_cast<unsigned>(*month),
                                  static_cast<unsigned>(*day),
                                  *hour, *minute, second, *tz_offset);
        }

        [[nodiscard]] std::vector<std::string_view> SplitWhitespace(std::string_view s)
        {
            std::vector<std::string_view> tokens;
            std::size_t i = 0;
            while (i < s.size())
            {
                while (i < s.size() && IsAsciiSpace(s[i]))
                {
                    ++i;
                }
                const std::size_t start = i;
                while (i < s.size() && !IsAsciiSpace(s[i]))
                {
                    ++i;
                }
                if (i > start)
                {
                    tokens.push_back(s.substr(start, i - start));
                }
            }
            return tokens;
        }
    }

    TimePoint SystemNow()
    {
        return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    }

    std::string ToIso8601(TimePoint tp)
    {
        const auto days = std::chrono::floor<std::chrono::days>(tp);
        const std::chrono::year_month_day ymd{days};
        const std::chrono::hh_mm_ss hms{tp - days};
        return fmt::format("{:04d}-{:02d}-{:02d}T{:02d}:{:02d}:{:02d}Z",
                           static_cast<int>(ymd.year()),
                           static_cast<unsigned>(ymd.month()),
                           static_cast<unsigned>(ymd.day()),
                           static_cast<int>(hms.hours().count()),
                           static_cast<int>(hms.minutes().count()),
                           static_cast<int>(hms.seconds().count()));
    }

    Result<TimePoint> FromIso8601(std::string_view s)
    {
        // Strict: "YYYY-MM-DDTHH:MM:SSZ"
        if (s.size() != 20 || s[4] != '-' || s[7] != '-' || s[10] != 'T'
            || s[13] != ':' || s[16] != ':' || s[19] != 'Z')
        {
            return MakeError(ErrorCode::Parse, "expected ISO-8601 UTC timestamp (YYYY-MM-DDTHH:MM:SSZ)");
        }
        const auto year = ParseDigits(s.substr(0, 4));
        const auto month = ParseDigits(s.substr(5, 2));
        const auto day = ParseDigits(s.substr(8, 2));
        const auto hour = ParseDigits(s.substr(11, 2));
        const auto minute = ParseDigits(s.substr(14, 2));
        const auto second = ParseDigits(s.substr(17, 2));
        if (!year || !month || !day || !hour || !minute || !second)
        {
            return MakeError(ErrorCode::Parse, "invalid digits in ISO-8601 timestamp");
        }
        return BuildTimePoint(*year,
                              static_cast<unsigned>(*month),
                              static_cast<unsigned>(*day),
                              *hour, *minute, *second, 0);
    }

    Result<TimePoint> ParseRfc822(std::string_view raw)
    {
        std::string_view s = Trim(raw);
        if (s.empty())
        {
            return MakeError(ErrorCode::Parse, "date string is empty");
        }

        // Tolerate ISO-8601 timestamps found in real-world feeds.
        if (s.size() >= 16 && IsAsciiDigit(s[0]) && s[4] == '-' && s[7] == '-')
        {
            return ParseIso8601Lenient(s);
        }

        // Strip optional weekday prefix ("Mon," / "Wednesday," etc.).
        if (const std::size_t comma = s.find(','); comma != std::string_view::npos)
        {
            s = Trim(s.substr(comma + 1));
        }

        const auto tokens = SplitWhitespace(s);
        if (tokens.size() < 4 || tokens.size() > 5)
        {
            return MakeError(ErrorCode::Parse, "invalid RFC 822 date format");
        }

        if (tokens[0].size() > 2)
        {
            return MakeError(ErrorCode::Parse, "invalid day in RFC 822 date");
        }
        const auto day = ParseDigits(tokens[0]);
        const auto month = ParseMonthAbbrev(tokens[1]);
        if (!day || !month)
        {
            return MakeError(ErrorCode::Parse, "invalid day or month in RFC 822 date");
        }

        if (tokens[2].size() != 2 && tokens[2].size() != 4)
        {
            return MakeError(ErrorCode::Parse, "invalid year in RFC 822 date");
        }
        auto year = ParseDigits(tokens[2]);
        if (!year)
        {
            return MakeError(ErrorCode::Parse, "invalid year digits in RFC 822 date");
        }
        if (tokens[2].size() == 2)
        {
            *year = (*year < 50) ? (2000 + *year) : (1900 + *year);
        }

        // Time token: HH:MM or HH:MM:SS (allow 1-2 digit hour).
        const std::string_view time_tok = tokens[3];
        const std::size_t c1 = time_tok.find(':');
        if (c1 == std::string_view::npos || c1 == 0 || c1 > 2)
        {
            return MakeError(ErrorCode::Parse, "invalid time in RFC 822 date");
        }
        const auto hour = ParseDigits(time_tok.substr(0, c1));
        int minute = 0;
        int second = 0;
        const std::size_t c2 = time_tok.find(':', c1 + 1);
        if (c2 == std::string_view::npos)
        {
            const std::string_view min_sv = time_tok.substr(c1 + 1);
            if (min_sv.size() != 2)
            {
                return MakeError(ErrorCode::Parse, "invalid minutes in RFC 822 date");
            }
            const auto parsed_min = ParseDigits(min_sv);
            if (!parsed_min)
            {
                return MakeError(ErrorCode::Parse, "invalid minute digits in RFC 822 date");
            }
            minute = *parsed_min;
        }
        else
        {
            const std::string_view min_sv = time_tok.substr(c1 + 1, c2 - c1 - 1);
            const std::string_view sec_sv = time_tok.substr(c2 + 1);
            if (min_sv.size() != 2 || sec_sv.size() != 2)
            {
                return MakeError(ErrorCode::Parse, "invalid time components in RFC 822 date");
            }
            const auto parsed_min = ParseDigits(min_sv);
            const auto parsed_sec = ParseDigits(sec_sv);
            if (!parsed_min || !parsed_sec)
            {
                return MakeError(ErrorCode::Parse, "invalid time digits in RFC 822 date");
            }
            minute = *parsed_min;
            second = *parsed_sec;
        }
        if (!hour)
        {
            return MakeError(ErrorCode::Parse, "invalid hour digits in RFC 822 date");
        }

        const std::string_view tz_tok = (tokens.size() == 5) ? tokens[4] : std::string_view{};
        const auto tz_offset = ParseTimezoneOffsetMinutes(tz_tok);
        if (!tz_offset)
        {
            return MakeError(ErrorCode::Parse, "unrecognized timezone in RFC 822 date");
        }

        return BuildTimePoint(*year, *month, static_cast<unsigned>(*day),
                              *hour, minute, second, *tz_offset);
    }

    std::string FormatDate(TimePoint tp)
    {
        const auto days = std::chrono::floor<std::chrono::days>(tp);
        const std::chrono::year_month_day ymd{days};
        return fmt::format("{:04d}-{:02d}-{:02d}",
                           static_cast<int>(ymd.year()),
                           static_cast<unsigned>(ymd.month()),
                           static_cast<unsigned>(ymd.day()));
    }

    std::string FormatDateTime(TimePoint tp)
    {
        const auto days = std::chrono::floor<std::chrono::days>(tp);
        const std::chrono::year_month_day ymd{days};
        const std::chrono::hh_mm_ss hms{tp - days};
        return fmt::format("{:04d}-{:02d}-{:02d} {:02d}:{:02d}",
                           static_cast<int>(ymd.year()),
                           static_cast<unsigned>(ymd.month()),
                           static_cast<unsigned>(ymd.day()),
                           static_cast<int>(hms.hours().count()),
                           static_cast<int>(hms.minutes().count()));
    }
}
