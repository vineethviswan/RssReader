//
// Created by Vineeth on 11/16/2026.
//
#pragma once

#ifndef RSSREADER_STRING_HPP
#define RSSREADER_STRING_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace rss::util
{
    [[nodiscard]] std::string_view Trim(std::string_view);
    [[nodiscard]] std::string      ToLower(std::string_view);
    [[nodiscard]] std::optional<std::int64_t> ParseInt(std::string_view);
    [[nodiscard]] std::string      StripHtml(std::string_view);
    [[nodiscard]] std::string      Truncate(std::string_view, std::size_t max_code_points);
    [[nodiscard]] std::string      PadRight(std::string_view, std::size_t width);

}

#endif //RSSREADER_STRING_HPP
