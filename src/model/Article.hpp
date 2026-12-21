#pragma once

#include "utils/Time.hpp"

#include <string>

namespace rss
{
    struct Article
    {
        int id {};
        int feed_id {};
        std::string guid;                  // may be empty
        std::string title;
        std::string link;                  // unique key
        std::string summary;               // raw text/HTML from <description>
        std::string author;
        util::TimePoint published {};      // pubDate, or fetch time if missing/invalid
        bool read {};                      // reserved (Phase 2)
        bool starred {};                   // reserved (Phase 2)
    };
}
