#include "utils/String.hpp"

#include <charconv>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace rss::util
{
    namespace
    {
        [[nodiscard]] bool IsAsciiSpace(char ch) noexcept
        {
            const auto c = static_cast<unsigned char>(ch);
            return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
        }

        [[nodiscard]] bool IsAsciiAlpha(char ch) noexcept
        {
            const auto c = static_cast<unsigned char>(ch);
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        }

        [[nodiscard]] char AsciiToLower(char ch) noexcept
        {
            const auto c = static_cast<unsigned char>(ch);
            if (c >= 'A' && c <= 'Z')
            {
                return static_cast<char>(c + ('a' - 'A'));
            }
            return ch;
        }

        [[nodiscard]] std::size_t Utf8SeqLen(std::string_view s, std::size_t pos) noexcept
        {
            if (pos >= s.size())
            {
                return 0;
            }
            const auto lead = static_cast<unsigned char>(s[pos]);
            std::size_t len = 1;
            if (lead < 0x80)
            {
                len = 1;
            }
            else if ((lead & 0xE0) == 0xC0)
            {
                len = 2;
            }
            else if ((lead & 0xF0) == 0xE0)
            {
                len = 3;
            }
            else if ((lead & 0xF8) == 0xF0)
            {
                len = 4;
            }
            else
            {
                return 1;
            }

            const std::size_t remaining = s.size() - pos;
            if (len > remaining)
            {
                return 1;
            }
            for (std::size_t i = 1; i < len; ++i)
            {
                const auto cont = static_cast<unsigned char>(s[pos + i]);
                if ((cont & 0xC0) != 0x80)
                {
                    return 1;
                }
            }
            return len;
        }

        [[nodiscard]] std::size_t CountCodePoints(std::string_view s) noexcept
        {
            std::size_t count = 0;
            std::size_t pos = 0;
            while (pos < s.size())
            {
                pos += Utf8SeqLen(s, pos);
                ++count;
            }
            return count;
        }

        void AppendUtf8(std::string& out, std::uint32_t cp)
        {
            if (cp == 0 || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
            {
                return;
            }
            if (cp <= 0x7F)
            {
                out.push_back(static_cast<char>(cp));
            }
            else if (cp <= 0x7FF)
            {
                out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
            else if (cp <= 0xFFFF)
            {
                out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
            else
            {
                out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
            }
        }

        [[nodiscard]] bool EqualsIgnoreCaseAscii(std::string_view a, std::string_view b) noexcept
        {
            if (a.size() != b.size())
            {
                return false;
            }
            for (std::size_t i = 0; i < a.size(); ++i)
            {
                if (AsciiToLower(a[i]) != AsciiToLower(b[i]))
                {
                    return false;
                }
            }
            return true;
        }

        [[nodiscard]] bool IsBlockTag(std::string_view tag_content) noexcept
        {
            std::size_t i = 0;
            while (i < tag_content.size() && (tag_content[i] == '/' || IsAsciiSpace(tag_content[i])))
            {
                ++i;
            }
            const std::size_t name_start = i;
            while (i < tag_content.size() && !IsAsciiSpace(tag_content[i]) && tag_content[i] != '/')
            {
                ++i;
            }
            const std::string_view name = tag_content.substr(name_start, i - name_start);
            return EqualsIgnoreCaseAscii(name, "br") || EqualsIgnoreCaseAscii(name, "p")
                || EqualsIgnoreCaseAscii(name, "div") || EqualsIgnoreCaseAscii(name, "li")
                || EqualsIgnoreCaseAscii(name, "tr") || EqualsIgnoreCaseAscii(name, "td")
                || EqualsIgnoreCaseAscii(name, "th") || EqualsIgnoreCaseAscii(name, "hr")
                || EqualsIgnoreCaseAscii(name, "pre") || EqualsIgnoreCaseAscii(name, "blockquote")
                || EqualsIgnoreCaseAscii(name, "h1") || EqualsIgnoreCaseAscii(name, "h2")
                || EqualsIgnoreCaseAscii(name, "h3") || EqualsIgnoreCaseAscii(name, "h4")
                || EqualsIgnoreCaseAscii(name, "h5") || EqualsIgnoreCaseAscii(name, "h6");
        }

        [[nodiscard]] bool DecodeEntity(std::string_view entity, std::string& out)
        {
            if (entity == "amp")
            {
                out.push_back('&');
                return true;
            }
            if (entity == "lt")
            {
                out.push_back('<');
                return true;
            }
            if (entity == "gt")
            {
                out.push_back('>');
                return true;
            }
            if (entity == "quot")
            {
                out.push_back('"');
                return true;
            }
            if (entity == "apos")
            {
                out.push_back('\'');
                return true;
            }
            if (entity == "nbsp")
            {
                out.push_back(' ');
                return true;
            }
            if (entity.size() >= 2 && entity[0] == '#')
            {
                int base = 10;
                std::string_view digits = entity.substr(1);
                if (!digits.empty() && (digits[0] == 'x' || digits[0] == 'X'))
                {
                    base = 16;
                    digits.remove_prefix(1);
                }
                if (digits.empty())
                {
                    return false;
                }
                std::uint32_t value = 0;
                const char* begin = digits.data();
                const char* end = begin + digits.size();
                const auto [ptr, ec] = std::from_chars(begin, end, value, base);
                if (ec != std::errc{} || ptr != end || value == 0 || value > 0x10FFFF
                    || (value >= 0xD800 && value <= 0xDFFF))
                {
                    return false;
                }
                AppendUtf8(out, value);
                return true;
            }
            return false;
        }
    }

    std::string_view Trim(std::string_view s)
    {
        std::size_t first = 0;
        while (first < s.size() && IsAsciiSpace(s[first]))
        {
            ++first;
        }
        std::size_t last = s.size();
        while (last > first && IsAsciiSpace(s[last - 1]))
        {
            --last;
        }
        return s.substr(first, last - first);
    }

    std::string ToLower(std::string_view s)
    {
        std::string result;
        result.reserve(s.size());
        for (char ch : s)
        {
            result.push_back(AsciiToLower(ch));
        }
        return result;
    }

    std::optional<std::int64_t> ParseInt(std::string_view s)
    {
        if (s.empty())
        {
            return std::nullopt;
        }
        std::int64_t value = 0;
        const char* begin = s.data();
        const char* end = begin + s.size();
        const auto [ptr, ec] = std::from_chars(begin, end, value);
        if (ec != std::errc{} || ptr != end)
        {
            return std::nullopt;
        }
        return value;
    }

    std::string StripHtml(std::string_view input)
    {
        std::string decoded;
        decoded.reserve(input.size());

        std::size_t i = 0;
        while (i < input.size())
        {
            const char ch = input[i];
            if (ch == '<')
            {
                // HTML comment <!-- ... -->
                if (input.substr(i).starts_with("<!--"))
                {
                    const std::size_t close = input.find("-->", i + 4);
                    i = (close == std::string_view::npos) ? input.size() : (close + 3);
                    continue;
                }

                // Only treat as a tag if followed by alpha, '/', '!', or '?'.
                if (i + 1 < input.size())
                {
                    const char next = input[i + 1];
                    if (IsAsciiAlpha(next) || next == '/' || next == '!' || next == '?')
                    {
                        std::size_t j = i + 1;
                        char quote = '\0';
                        while (j < input.size())
                        {
                            const char tc = input[j];
                            if (quote != '\0')
                            {
                                if (tc == quote)
                                {
                                    quote = '\0';
                                }
                            }
                            else if (tc == '"' || tc == '\'')
                            {
                                quote = tc;
                            }
                            else if (tc == '>')
                            {
                                break;
                            }
                            ++j;
                        }
                        if (j < input.size() && input[j] == '>')
                        {
                            if (IsBlockTag(input.substr(i + 1, j - i - 1)))
                            {
                                decoded.push_back(' ');
                            }
                            i = j + 1;
                            continue;
                        }
                    }
                }
                decoded.push_back(ch);
                ++i;
            }
            else if (ch == '&')
            {
                const std::size_t semi = input.find(';', i + 1);
                if (semi != std::string_view::npos && semi - i <= 12)
                {
                    if (DecodeEntity(input.substr(i + 1, semi - i - 1), decoded))
                    {
                        i = semi + 1;
                        continue;
                    }
                }
                decoded.push_back(ch);
                ++i;
            }
            else
            {
                decoded.push_back(ch);
                ++i;
            }
        }

        // Collapse whitespace runs into a single space and trim ends.
        std::string collapsed;
        collapsed.reserve(decoded.size());
        bool pending_space = false;
        for (char ch : decoded)
        {
            if (IsAsciiSpace(ch))
            {
                if (!collapsed.empty())
                {
                    pending_space = true;
                }
            }
            else
            {
                if (pending_space)
                {
                    collapsed.push_back(' ');
                    pending_space = false;
                }
                collapsed.push_back(ch);
            }
        }
        return collapsed;
    }

    std::string Truncate(std::string_view s, std::size_t max_code_points)
    {
        if (max_code_points == 0)
        {
            return {};
        }

        const std::size_t total = CountCodePoints(s);
        if (total <= max_code_points)
        {
            return std::string{s};
        }

        const bool append_ellipsis = max_code_points > 3;
        const std::size_t keep = append_ellipsis ? (max_code_points - 3) : max_code_points;

        std::size_t pos = 0;
        std::size_t kept = 0;
        while (pos < s.size() && kept < keep)
        {
            pos += Utf8SeqLen(s, pos);
            ++kept;
        }

        std::string result;
        result.reserve(pos + (append_ellipsis ? 3U : 0U));
        result.append(s.substr(0, pos));
        if (append_ellipsis)
        {
            result.append("...");
        }
        return result;
    }

    std::string PadRight(std::string_view s, std::size_t width)
    {
        const std::size_t count = CountCodePoints(s);
        std::string result;
        result.reserve(s.size() + (count < width ? width - count : 0U));
        result.append(s);
        if (count < width)
        {
            result.append(width - count, ' ');
        }
        return result;
    }
}
