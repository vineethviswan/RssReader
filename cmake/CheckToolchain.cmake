# Verifies that the active C++ compiler supports the C++23 features required by this project.
include(CheckCXXSourceCompiles)

set(_rss_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
if(NOT MSVC)
    set(CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -std=c++23")
endif()

check_cxx_source_compiles("
#include <chrono>
#include <expected>
#include <string>

std::expected<std::chrono::year_month_day, std::string> make_date() {
    using namespace std::chrono;
    return year_month_day{year{2026}, month{11}, day{15}};
}

int main() {
    auto r = make_date();
    return r.has_value() && r->ok() ? 0 : 1;
}
" RSS_HAS_CXX23_FEATURES)

set(CMAKE_REQUIRED_FLAGS "${_rss_saved_required_flags}")
unset(_rss_saved_required_flags)

if(NOT RSS_HAS_CXX23_FEATURES)
    message(FATAL_ERROR
        "The configured C++ compiler (${CMAKE_CXX_COMPILER}) does not support "
        "required C++23 features (<expected> and std::chrono::year_month_day). "
        "Use MinGW-w64 GCC 13 or newer.")
endif()
