include(FetchContent)

# Silence third-party configure-time warnings and status noise (errors still show).
set(_rss_saved_fetchcontent_quiet "${FETCHCONTENT_QUIET}")
set(_rss_saved_suppress_dev "${CMAKE_SUPPRESS_DEVELOPER_WARNINGS}")
set(_rss_saved_log_level "${CMAKE_MESSAGE_LOG_LEVEL}")

set(FETCHCONTENT_QUIET ON)
set(CMAKE_SUPPRESS_DEVELOPER_WARNINGS ON)
set(CMAKE_MESSAGE_LOG_LEVEL WARNING)

if(POLICY CMP0218)
    cmake_policy(SET CMP0218 NEW)
    cmake_diagnostic(PUSH)
    cmake_diagnostic(SET CMD_DEPRECATED IGNORE RECURSE)
else()
    set(_rss_saved_warn_deprecated "${CMAKE_WARN_DEPRECATED}")
    set(CMAKE_WARN_DEPRECATED OFF)
endif()

function(_rss_silence_target_warnings target)
    if(TARGET ${target})
        get_target_property(_aliased ${target} ALIASED_TARGET)
        if(_aliased)
            return()
        endif()
        get_target_property(_type ${target} TYPE)
        if(NOT _type STREQUAL "INTERFACE_LIBRARY" AND NOT _type STREQUAL "UTILITY")
            if(MSVC)
                target_compile_options(${target} PRIVATE /w)
            else()
                target_compile_options(${target} PRIVATE -w)
            endif()
        endif()
    endif()
endfunction()

# --- fmt ---
FetchContent_Declare(fmt
    GIT_REPOSITORY https://github.com/fmtlib/fmt.git
    GIT_TAG 11.0.2
    SYSTEM)

# --- spdlog (external fmt) ---
set(SPDLOG_FMT_EXTERNAL ON CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.14.1
    SYSTEM)

# --- nlohmann_json ---
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
FetchContent_Declare(json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    SYSTEM)

# --- pugixml ---
FetchContent_Declare(pugixml
    GIT_REPOSITORY https://github.com/zeux/pugixml.git
    GIT_TAG v1.14
    SYSTEM)

# --- sqlite3 amalgamation (no CMakeLists in archive; built as a static target below) ---
FetchContent_Declare(sqlite3_src
    URL https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip)

# --- libcurl (static, Schannel TLS, HTTP(S) only) ---
if(NOT RSS_USE_SYSTEM_CURL)
    set(BUILD_CURL_EXE OFF CACHE BOOL "" FORCE)
    set(BUILD_LIBCURL_DOCS OFF CACHE BOOL "" FORCE)
    set(BUILD_MISC_DOCS OFF CACHE BOOL "" FORCE)
    set(ENABLE_CURL_MANUAL OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(BUILD_STATIC_LIBS ON CACHE BOOL "" FORCE)
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(HTTP_ONLY ON CACHE BOOL "" FORCE)
    set(CURL_USE_SCHANNEL ON CACHE BOOL "" FORCE)
    set(CURL_USE_OPENSSL OFF CACHE BOOL "" FORCE)
    set(CURL_USE_LIBPSL OFF CACHE BOOL "" FORCE)
    set(CURL_USE_LIBSSH2 OFF CACHE BOOL "" FORCE)
    set(USE_LIBIDN2 OFF CACHE BOOL "" FORCE)
    set(CURL_ZLIB OFF CACHE BOOL "" FORCE)
    set(CURL_BROTLI OFF CACHE BOOL "" FORCE)
    set(CURL_ZSTD OFF CACHE BOOL "" FORCE)
    set(CURL_DISABLE_LDAP ON CACHE BOOL "" FORCE)
    FetchContent_Declare(curl
        URL https://github.com/curl/curl/releases/download/curl-8_10_1/curl-8.10.1.tar.xz)
    FetchContent_MakeAvailable(curl)
else()
    find_package(CURL REQUIRED)
endif()

FetchContent_MakeAvailable(fmt spdlog json pugixml sqlite3_src)

add_library(sqlite3 STATIC ${sqlite3_src_SOURCE_DIR}/sqlite3.c)
target_include_directories(sqlite3 SYSTEM PUBLIC ${sqlite3_src_SOURCE_DIR})
target_compile_definitions(sqlite3 PRIVATE SQLITE_DQS=0 SQLITE_OMIT_LOAD_EXTENSION)

if(RSS_BUILD_TESTS)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
        SYSTEM)
    FetchContent_MakeAvailable(googletest)
endif()

# Suppress compile-time warnings on third-party library targets only (PRIVATE).
foreach(_rss_dep_target
        fmt spdlog pugixml sqlite3
        libcurl libcurl_static libcurl_object
        gtest gtest_main gmock gmock_main)
    _rss_silence_target_warnings(${_rss_dep_target})
endforeach()
unset(_rss_dep_target)

# Restore full CMake diagnostics for our own project code.
if(POLICY CMP0218)
    cmake_diagnostic(POP)
else()
    set(CMAKE_WARN_DEPRECATED "${_rss_saved_warn_deprecated}")
    unset(_rss_saved_warn_deprecated)
endif()
set(FETCHCONTENT_QUIET "${_rss_saved_fetchcontent_quiet}")
set(CMAKE_SUPPRESS_DEVELOPER_WARNINGS "${_rss_saved_suppress_dev}")
set(CMAKE_MESSAGE_LOG_LEVEL "${_rss_saved_log_level}")
unset(_rss_saved_fetchcontent_quiet)
unset(_rss_saved_suppress_dev)
unset(_rss_saved_log_level)
