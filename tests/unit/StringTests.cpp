#include "utils/String.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <string>

using namespace rss::util;

TEST(StringTests, TrimHandlesWhitespace)
{
    EXPECT_EQ(Trim(""), "");
    EXPECT_EQ(Trim("   \t\r\n  "), "");
    EXPECT_EQ(Trim("hello"), "hello");
    EXPECT_EQ(Trim("  hello world \t\n"), "hello world");
}

TEST(StringTests, ToLowerAsciiOnly)
{
    EXPECT_EQ(ToLower("HTTPS://Example.COM/Feed"), "https://example.com/feed");
    EXPECT_EQ(ToLower("123-abc_XYZ"), "123-abc_xyz");
}

TEST(StringTests, ParseIntValidAndInvalid)
{
    EXPECT_EQ(ParseInt("0"), 0);
    EXPECT_EQ(ParseInt("42"), 42);
    EXPECT_EQ(ParseInt("-5"), -5);
    EXPECT_EQ(ParseInt("9223372036854775807"), std::numeric_limits<std::int64_t>::max());
    EXPECT_EQ(ParseInt("-9223372036854775808"), std::numeric_limits<std::int64_t>::min());

    EXPECT_FALSE(ParseInt("").has_value());
    EXPECT_FALSE(ParseInt(" 42").has_value());
    EXPECT_FALSE(ParseInt("42 ").has_value());
    EXPECT_FALSE(ParseInt("+42").has_value());
    EXPECT_FALSE(ParseInt("12abc").has_value());
    EXPECT_FALSE(ParseInt("9223372036854775808").has_value());
    EXPECT_FALSE(ParseInt("-9223372036854775809").has_value());
}

TEST(StringTests, StripHtmlTagsEntitiesAndWhitespace)
{
    EXPECT_EQ(StripHtml("<p>Hello <b>world</b>!</p>"), "Hello world!");
    EXPECT_EQ(StripHtml("<div><p>One</p><p>Two</p></div>"), "One Two");
    EXPECT_EQ(StripHtml("Line1<br/>Line2"), "Line1 Line2");
    EXPECT_EQ(StripHtml("A &amp; B &lt; C &gt; D &quot;E&#39;s&quot;"), "A & B < C > D \"E's\"");
    EXPECT_EQ(StripHtml("hello&nbsp;&nbsp;world"), "hello world");
    EXPECT_EQ(StripHtml("&#65;&#x42;&#x43;"), "ABC");
    EXPECT_EQ(StripHtml("   lots   of \n\t  space   "), "lots of space");
    EXPECT_EQ(StripHtml("<!-- hidden -->visible"), "visible");
    EXPECT_EQ(StripHtml("<a title=\"1 > 0\">link</a>"), "link");
}

TEST(StringTests, TruncateUtf8Safe)
{
    EXPECT_EQ(Truncate("short", 10), "short");
    EXPECT_EQ(Truncate("exact", 5), "exact");
    EXPECT_EQ(Truncate("hello world", 8), "hello...");
    EXPECT_EQ(Truncate("abcdef", 3), "abc");
    EXPECT_EQ(Truncate("abcdef", 0), "");

    // Multibyte UTF-8: "café" is 4 code points (5 bytes); "🚀🌟✨🔥🎉" is 5 code points.
    EXPECT_EQ(Truncate("caf\xC3\xA9", 4), "caf\xC3\xA9");
    EXPECT_EQ(Truncate("caf\xC3\xA9 latte", 7), "caf\xC3\xA9...");
    EXPECT_EQ(Truncate("\xF0\x9F\x9A\x80\xF0\x9F\x8C\x9F\xE2\x9C\xA8\xF0\x9F\x94\xA5\xF0\x9F\x8E\x89", 4),
              "\xF0\x9F\x9A\x80...");
}

TEST(StringTests, PadRightUtf8Aware)
{
    EXPECT_EQ(PadRight("abc", 5), "abc  ");
    EXPECT_EQ(PadRight("abcdef", 5), "abcdef");
    // "café" has 4 code points (5 bytes) -> padded to width 6 adds 2 spaces.
    EXPECT_EQ(PadRight("caf\xC3\xA9", 6), std::string("caf\xC3\xA9  "));
}
