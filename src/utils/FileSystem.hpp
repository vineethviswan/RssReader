//
// Created by Vineeth on 11/16/2026.
//
#pragma once
#ifndef RSSREADER_FILESYSTEM_HPP
#define RSSREADER_FILESYSTEM_HPP

#include "core/Error.hpp"

#include <filesystem>

namespace rss::util
{
    [[nodiscard]] std::filesystem::path ExecutableDirectory();
    [[nodiscard]] Result<void> EnsureParentDirectory(const std::filesystem::path&);
    [[nodiscard]] Result<std::string> ReadTextFile(const std::filesystem::path&);

}

#endif //RSSREADER_FILESYSTEM_HPP
