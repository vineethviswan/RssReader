cmake_minimum_required(VERSION 3.28)
project(rss_reader VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(RSS_BUILD_TESTS        "Build unit/integration tests" ON)
option(RSS_STATIC_RUNTIME     "Link libgcc/libstdc++/winpthread statically" ON)
option(RSS_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
option(RSS_USE_SYSTEM_CURL    "Use find_package(CURL) instead of FetchContent (fallback)" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(CheckToolchain)
include(CompilerWarnings)
include(Dependencies)

add_subdirectory(src)

if(RSS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
