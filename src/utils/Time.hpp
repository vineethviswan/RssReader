//
// Created by Vineeth on 11/16/2026.
//
#pragma once

#ifndef RSSREADER_TIME_HPP
#define RSSREADER_TIME_HPP

#include "core/Error.hpp"

#include <chrono>
#include <functional>
#include <string>
#include <string_view>

namespace rss::util
{
    using TimePoint = std::chrono::sys_seconds;
    using NowFn = std::function<TimePoint()>;

    [[nodiscard]] TimePoint SystemNow();
    [[nodiscard]] std::string ToIso8601(TimePoint);
    [[nodiscard]] Result<TimePoint> FromIso8601(std::string_view);
    [[nodiscard]] Result<TimePoint> ParseRfc822 (std::string_view);
    [[nodiscard]] std::string FormatDate(TimePoint);
    [[nodiscard]] std::string FormatDateTime(TimePoint);

}

#endif //RSSREADER_TIME_HPP
