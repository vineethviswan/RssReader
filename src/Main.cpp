#include <curl/curl.h>
#include <fmt/core.h>
#include <nlohmann/json.hpp>
#include <pugixml.hpp>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/spdlog.h>
#include <sqlite3.h>

#include <exception>
#include <filesystem>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

namespace
{
    int RunSpike()
    {
#ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
#endif
        fmt::print("RSS Reader Stage 0 dependency spike\n");
        fmt::print("  fmt:      {}\n", FMT_VERSION);

        // spdlog -> temp file
        std::error_code ec;
        const auto log_path = std::filesystem::temp_directory_path(ec) / "rss_reader_spike.log";
        if (ec)
        {
            fmt::print(stderr, "error: failed to locate temp directory: {}\n", ec.message());
            return 1;
        }
        auto logger = spdlog::basic_logger_mt("rss_spike", log_path.string(), true);
        logger->info("Stage 0 dependency spike started");
        logger->flush();
        spdlog::drop("rss_spike");
        fmt::print("  spdlog:   {} (wrote {})\n", SPDLOG_VERSION, log_path.string());

        // sqlite3 -> :memory: SELECT sqlite_version()
        sqlite3* db = nullptr;
        if (sqlite3_open(":memory:", &db) != SQLITE_OK)
        {
            const std::string err = db != nullptr ? sqlite3_errmsg(db) : "out of memory";
            if (db != nullptr)
            {
                sqlite3_close(db);
            }
            fmt::print(stderr, "error: sqlite3_open failed: {}\n", err);
            return 1;
        }
        sqlite3_stmt* stmt = nullptr;
        std::string sqlite_ver = "unknown";
        if (sqlite3_prepare_v2(db, "SELECT sqlite_version();", -1, &stmt, nullptr) == SQLITE_OK)
        {
            if (sqlite3_step(stmt) == SQLITE_ROW)
            {
                const auto* text = sqlite3_column_text(stmt, 0);
                if (text != nullptr)
                {
                    sqlite_ver = reinterpret_cast<const char*>(text);
                }
            }
            sqlite3_finalize(stmt);
        }
        sqlite3_close(db);
        fmt::print("  sqlite3:  {}\n", sqlite_ver);

        // libcurl
        fmt::print("  libcurl:  {}\n", curl_version());

        // pugixml
        constexpr const char* kXml = "<rss version=\"2.0\"><channel><title>Spike</title></channel></rss>";
        pugi::xml_document doc;
        const auto xml_res = doc.load_string(kXml);
        if (!xml_res)
        {
            fmt::print(stderr, "error: pugixml failed: {}\n", xml_res.description());
            return 1;
        }
        fmt::print("  pugixml:  parsed title='{}'\n", doc.child("rss").child("channel").child_value("title"));

        // nlohmann_json
        const auto json = nlohmann::json::parse(R"({"ok": true, "stage": 0})", nullptr, false);
        if (json.is_discarded() || !json.is_object())
        {
            fmt::print(stderr, "error: nlohmann_json parse failed\n");
            return 1;
        }
        fmt::print("  json:     ok={} stage={}\n", json["ok"].get<bool>(), json["stage"].get<int>());

        spdlog::shutdown();
        return 0;
    }
}

int main()
{
    try
    {
        return RunSpike();
    }
    catch (const std::exception& e)
    {
        fmt::print(stderr, "internal error: {}\n", e.what());
        return 1;
    }
}
