//
// Created by Vineeth on 11/16/2026.
//
#pragma once
#ifndef RSSREADER_URL_HPP
#define RSSREADER_URL_HPP

#include "core/Error.hpp"

#include <string>
#include <string_view>

namespace rss::util
{
    struct ParsedUrl
    {
        std::string scheme, host, rest;
    };

    [[nodiscard]] Result<ParsedUrl> ParseUrl(std::string_view);
    [[nodiscard]] Result<std::string> NormalizeUrl(std::string_view); // trim; lowercase scheme+host; keep rest verbatim
    [[nodiscard]] bool IsHttpUrl(std::string_view);
}

#endif //RSSREADER_URL_HPP
