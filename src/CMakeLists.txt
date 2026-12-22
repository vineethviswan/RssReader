add_library(rss_core STATIC
    utils/Time.cpp
    utils/String.cpp
    utils/Url.cpp
    utils/FileSystem.cpp
    "${PROJECT_SOURCE_DIR}/vendor/json/json.hpp"
    "${PROJECT_SOURCE_DIR}/vendor/httplib/httplib.h"
)

target_include_directories(rss_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(rss_core PUBLIC
    fmt::fmt
    spdlog::spdlog
    rss_vendor
    sqlite3
    pugixml::pugixml
    CURL::libcurl
)
target_compile_definitions(rss_core PUBLIC
    NOMINMAX
    WIN32_LEAN_AND_MEAN
    UNICODE
    _UNICODE
)
rss_set_warnings(rss_core)

add_executable(rss Main.cpp app/Application.hpp)
target_link_libraries(rss PRIVATE rss_core)
rss_set_warnings(rss)

if(RSS_STATIC_RUNTIME AND MINGW)
    # CLion 2026.3's bundled MinGW-w64 (GCC 15.2) has a broken static libpthread.a
    # (__intrinsic_setjmpex / __ms_vsnprintf mismatch), so link libgcc/libstdc++ statically
    # and ship libwinpthread-1.dll alongside rss.exe.
    target_link_options(rss PRIVATE -static-libgcc -static-libstdc++)
    get_filename_component(_rss_mingw_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    if(EXISTS "${_rss_mingw_bin}/libwinpthread-1.dll")
        add_custom_command(TARGET rss POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${_rss_mingw_bin}/libwinpthread-1.dll"
                "$<TARGET_FILE_DIR:rss>/libwinpthread-1.dll"
            COMMENT "Copying libwinpthread-1.dll alongside rss.exe"
        )
    endif()
    unset(_rss_mingw_bin)
endif()
