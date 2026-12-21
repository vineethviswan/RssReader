#include "utils/Url.hpp"

#include "utils/String.hpp"

#include <string>
#include <string_view>

namespace rss::util
{
    namespace
    {
        [[nodiscard]] bool HasControlOrWhitespace(std::string_view s) noexcept
        {
            for (char ch : s)
            {
                const auto c = static_cast<unsigned char>(ch);
                if (c <= 0x20 || c == 0x7F)
                {
                    return true;
                }
            }
            return false;
        }

        [[nodiscard]] bool IsValidPort(std::string_view port) noexcept
        {
            if (port.empty() || port.size() > 5)
            {
                return false;
            }
            unsigned value = 0;
            for (char ch : port)
            {
                const auto c = static_cast<unsigned char>(ch);
                if (c < '0' || c > '9')
                {
                    return false;
                }
                value = value * 10U + static_cast<unsigned>(c - '0');
            }
            return value >= 1U && value <= 65535U;
        }
    }

    Result<ParsedUrl> ParseUrl(std::string_view raw)
    {
        const std::string_view trimmed = Trim(raw);
        if (trimmed.empty())
        {
            return MakeError(ErrorCode::InvalidArgument, "URL is empty");
        }
        if (HasControlOrWhitespace(trimmed))
        {
            return MakeError(ErrorCode::InvalidArgument, "URL must not contain whitespace");
        }

        const std::size_t scheme_sep = trimmed.find("://");
        if (scheme_sep == std::string_view::npos)
        {
            return MakeError(ErrorCode::InvalidArgument, "URL must include http:// or https://");
        }

        std::string scheme = ToLower(trimmed.substr(0, scheme_sep));
        if (scheme != "http" && scheme != "https")
        {
            return MakeError(ErrorCode::InvalidArgument, "URL scheme must be http or https");
        }

        const std::string_view after_scheme = trimmed.substr(scheme_sep + 3);
        const std::size_t rest_pos = after_scheme.find_first_of("/?#");
        const std::string_view authority = (rest_pos == std::string_view::npos)
            ? after_scheme
            : after_scheme.substr(0, rest_pos);
        const std::string_view tail = (rest_pos == std::string_view::npos)
            ? std::string_view{}
            : after_scheme.substr(rest_pos);

        if (authority.empty())
        {
            return MakeError(ErrorCode::InvalidArgument, "URL is missing a host");
        }

        std::string_view host_view;
        std::string_view port_with_colon;

        if (authority.front() == '[')
        {
            // IPv6 literal host, e.g. [::1] or [::1]:8080
            const std::size_t close_bracket = authority.find(']');
            if (close_bracket == std::string_view::npos || close_bracket == 1)
            {
                return MakeError(ErrorCode::InvalidArgument, "URL has an invalid IPv6 host");
            }
            host_view = authority.substr(0, close_bracket + 1);
            if (close_bracket + 1 < authority.size())
            {
                if (authority[close_bracket + 1] != ':')
                {
                    return MakeError(ErrorCode::InvalidArgument, "URL has an invalid authority");
                }
                port_with_colon = authority.substr(close_bracket + 1);
                if (!IsValidPort(port_with_colon.substr(1)))
                {
                    return MakeError(ErrorCode::InvalidArgument, "URL has an invalid port");
                }
            }
        }
        else
        {
            const std::size_t colon = authority.find(':');
            if (colon != std::string_view::npos)
            {
                host_view = authority.substr(0, colon);
                port_with_colon = authority.substr(colon);
                if (!IsValidPort(port_with_colon.substr(1)))
                {
                    return MakeError(ErrorCode::InvalidArgument, "URL has an invalid port");
                }
            }
            else
            {
                host_view = authority;
            }
        }

        if (host_view.empty() || host_view.find('@') != std::string_view::npos
            || host_view.find('\\') != std::string_view::npos)
        {
            return MakeError(ErrorCode::InvalidArgument, "URL has an invalid host");
        }

        std::string rest;
        rest.reserve(port_with_colon.size() + tail.size());
        rest.append(port_with_colon);
        rest.append(tail);

        return ParsedUrl{
            .scheme = std::move(scheme),
            .host = ToLower(host_view),
            .rest = std::move(rest),
        };
    }

    Result<std::string> NormalizeUrl(std::string_view raw)
    {
        auto parsed = ParseUrl(raw);
        if (!parsed)
        {
            return std::unexpected(parsed.error());
        }
        std::string out;
        out.reserve(parsed->scheme.size() + 3U + parsed->host.size() + parsed->rest.size());
        out.append(parsed->scheme);
        out.append("://");
        out.append(parsed->host);
        out.append(parsed->rest);
        return out;
    }

    bool IsHttpUrl(std::string_view raw)
    {
        return ParseUrl(raw).has_value();
    }
}
