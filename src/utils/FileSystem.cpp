#include "utils/FileSystem.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#ifdef _WIN32
#include <windows.h>
#endif

namespace rss::util
{
    std::filesystem::path ExecutableDirectory()
    {
#ifdef _WIN32
        std::wstring buffer(MAX_PATH, L'\0');
        constexpr std::size_t max_buffer_size = 32768;
        while (buffer.size() <= max_buffer_size)
        {
            const DWORD copied = GetModuleFileNameW(
                nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
            if (copied == 0)
            {
                break;
            }
            if (copied < buffer.size())
            {
                buffer.resize(copied);
                return std::filesystem::path{buffer}.parent_path();
            }
            buffer.resize(buffer.size() * 2);
        }
#endif
        std::error_code ec;
        return std::filesystem::current_path(ec);
    }

    Result<void> EnsureParentDirectory(const std::filesystem::path& path)
    {
        const std::filesystem::path parent = path.parent_path();
        if (parent.empty())
        {
            return {};
        }

        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
        if (ec)
        {
            return MakeError(
                ErrorCode::Io,
                "failed to create directory '" + parent.string() + "': " + ec.message());
        }
        return {};
    }

    Result<std::string> ReadTextFile(const std::filesystem::path& path)
    {
        std::error_code ec;
        if (std::filesystem::is_directory(path, ec))
        {
            return MakeError(ErrorCode::Io, "path is a directory: '" + path.string() + "'");
        }

        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file)
        {
            return MakeError(ErrorCode::Io, "failed to open file '" + path.string() + "'");
        }

        const std::streampos end_pos = file.tellg();
        if (end_pos < 0)
        {
            return MakeError(ErrorCode::Io, "failed to determine size of file '" + path.string() + "'");
        }

        const auto file_size = static_cast<std::size_t>(end_pos);
        std::string content(file_size, '\0');
        file.seekg(0, std::ios::beg);
        if (file_size > 0)
        {
            file.read(content.data(), static_cast<std::streamsize>(file_size));
            if (!file)
            {
                return MakeError(ErrorCode::Io, "failed to read file '" + path.string() + "'");
            }
        }

        // Strip UTF-8 BOM if present.
        if (content.size() >= 3
            && static_cast<unsigned char>(content[0]) == 0xEF
            && static_cast<unsigned char>(content[1]) == 0xBB
            && static_cast<unsigned char>(content[2]) == 0xBF)
        {
            content.erase(0, 3);
        }

        return content;
    }
}
