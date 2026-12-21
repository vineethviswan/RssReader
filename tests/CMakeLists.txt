include(GoogleTest)

add_executable(rss_tests
    LoggerTests.cpp
    unit/TimeTests.cpp
    unit/StringTests.cpp
    unit/UrlTests.cpp
)

target_link_libraries(rss_tests PRIVATE rss_core GTest::gtest_main)
target_include_directories(rss_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src/logging
)
rss_set_warnings(rss_tests)

gtest_discover_tests(rss_tests DISCOVERY_MODE PRE_TEST)
