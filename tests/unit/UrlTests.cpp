#include "utils/Url.hpp"

#include <gtest/gtest.h>

using namespace rss;
using namespace rss::util;

TEST(UrlTests, ParseAndNormalizeValidUrls)
{
    const auto parsed = ParseUrl("  HTTPS://Example.COM:8080/Feed.xml?a=1&b=2#top  ");
    ASSERT_TRUE(parsed.has_value()) << parsed.error().message;
    EXPECT_EQ(parsed->scheme, "https");
    EXPECT_EQ(parsed->host, "example.com");
    EXPECT_EQ(parsed->rest, ":8080/Feed.xml?a=1&b=2#top");

    const auto normalized = NormalizeUrl("  HTTPS://Example.COM:8080/Feed.xml?a=1&b=2#top  ");
    ASSERT_TRUE(normalized.has_value()) << normalized.error().message;
    EXPECT_EQ(*normalized, "https://example.com:8080/Feed.xml?a=1&b=2#top");

    EXPECT_TRUE(IsHttpUrl("http://example.com"));
    EXPECT_TRUE(IsHttpUrl("https://example.com/"));
    EXPECT_TRUE(IsHttpUrl("http://[::1]:8080/rss"));
}

TEST(UrlTests, PreservesTrailingSlashAndQueryCase)
{
    const auto normalized = NormalizeUrl("http://EXAMPLE.org/Path/To/Feed/?Key=Val");
    ASSERT_TRUE(normalized.has_value()) << normalized.error().message;
    EXPECT_EQ(*normalized, "http://example.org/Path/To/Feed/?Key=Val");
}

TEST(UrlTests, RejectsInvalidUrls)
{
    const char* bad_urls[] = {
        "",
        "   ",
        "example.com/feed.xml",
        "ftp://example.com/feed.xml",
        "https://",
        "https:///path",
        "https://example .com/feed",
        "https://example.com/feed with spaces",
        "https://example.com:abc/feed",
        "https://example.com:99999/feed",
        "https://example.com:/feed",
    };

    for (const char* url : bad_urls)
    {
        const auto res = ParseUrl(url);
        EXPECT_FALSE(res.has_value()) << "Expected failure for: " << url;
        if (!res)
        {
            EXPECT_EQ(res.error().code, ErrorCode::InvalidArgument);
        }
        EXPECT_FALSE(IsHttpUrl(url));
    }
}
