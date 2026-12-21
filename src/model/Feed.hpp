#pragma once

#include "utils/Time.hpp"

#include <optional>
#include <string>

namespace rss
{
    struct Feed
    {
        int id {};
        std::string name;                          // "" = not yet known
        std::string url;                           // normalized, unique
        std::string category;                      // stored, unused in Phase 1
        util::TimePoint created_at {};
        std::optional<util::TimePoint> last_updated;
        std::optional<std::string> etag;
        std::optional<std::string> last_modified;  // raw HTTP header value
        std::optional<std::string> last_error;
        int failure_count {};

        [[nodiscard]] std::string DisplayName() const
        {
            return name.empty() ? url : name;
        }
    };
}
