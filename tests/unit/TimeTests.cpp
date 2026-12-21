#include "utils/Time.hpp"

#include <gtest/gtest.h>

#include <chrono>

using namespace rss;
using namespace rss::util;

namespace
{
    TimePoint MakeUtc(int year, unsigned month, unsigned day, int hour, int minute, int second)
    {
        const std::chrono::year_month_day ymd{
            std::chrono::year{year},
            std::chrono::month{month},
            std::chrono::day{day}
        };
        return std::chrono::sys_days{ymd}
            + std::chrono::hours{hour}
            + std::chrono::minutes{minute}
            + std::chrono::seconds{second};
    }
}

TEST(TimeTests, Iso8601RoundTrip)
{
    const TimePoint tp = MakeUtc(2026, 11, 15, 14, 2, 11);
    const std::string iso = ToIso8601(tp);
    EXPECT_EQ(iso, "2026-11-15T14:02:11Z");

    const auto parsed = FromIso8601(iso);
    ASSERT_TRUE(parsed.has_value()) << parsed.error().message;
    EXPECT_EQ(*parsed, tp);
}

TEST(TimeTests, EpochAndLeapDay)
{
    const TimePoint epoch = MakeUtc(1970, 1, 1, 0, 0, 0);
    EXPECT_EQ(ToIso8601(epoch), "1970-01-01T00:00:00Z");

    const auto parsed_epoch = FromIso8601("1970-01-01T00:00:00Z");
    ASSERT_TRUE(parsed_epoch.has_value());
    EXPECT_EQ(*parsed_epoch, epoch);

    const auto leap = FromIso8601("2024-02-29T12:30:45Z");
    ASSERT_TRUE(leap.has_value());
    EXPECT_EQ(ToIso8601(*leap), "2024-02-29T12:30:45Z");

    const auto non_leap = FromIso8601("2023-02-29T12:30:45Z");
    ASSERT_FALSE(non_leap.has_value());
    EXPECT_EQ(non_leap.error().code, ErrorCode::Parse);
}

TEST(TimeTests, FromIso8601RejectsMalformed)
{
    EXPECT_FALSE(FromIso8601("").has_value());
    EXPECT_FALSE(FromIso8601("2026-11-15 14:02:11Z").has_value());
    EXPECT_FALSE(FromIso8601("2026-11-15T14:02:11+00:00").has_value());
    EXPECT_FALSE(FromIso8601("2026-13-01T00:00:00Z").has_value());
    EXPECT_FALSE(FromIso8601("2026-11-15T24:00:00Z").has_value());
    EXPECT_FALSE(FromIso8601("2026-11-15T14:60:00Z").has_value());
    EXPECT_FALSE(FromIso8601("2026-11-15T14:02:60Z").has_value());
}

TEST(TimeTests, FormatHelpers)
{
    const TimePoint tp = MakeUtc(2026, 11, 15, 9, 5, 42);
    EXPECT_EQ(FormatDate(tp), "2026-11-15");
    EXPECT_EQ(FormatDateTime(tp), "2026-11-15 09:05");
}

TEST(TimeTests, ParseRfc822ZonesAndFormats)
{
    const auto gmt = ParseRfc822("Wed, 02 Oct 2002 15:00:00 GMT");
    ASSERT_TRUE(gmt.has_value()) << gmt.error().message;
    EXPECT_EQ(ToIso8601(*gmt), "2002-10-02T15:00:00Z");

    const auto plus_zero = ParseRfc822("Thu, 01 Jan 1970 00:00:00 +0000");
    ASSERT_TRUE(plus_zero.has_value()) << plus_zero.error().message;
    EXPECT_EQ(ToIso8601(*plus_zero), "1970-01-01T00:00:00Z");

    const auto minus_five = ParseRfc822("Wed, 02 Oct 2002 10:00:00 -0500");
    ASSERT_TRUE(minus_five.has_value()) << minus_five.error().message;
    EXPECT_EQ(ToIso8601(*minus_five), "2002-10-02T15:00:00Z");

    const auto est = ParseRfc822("Wed, 02 Oct 2002 10:00:00 EST");
    ASSERT_TRUE(est.has_value()) << est.error().message;
    EXPECT_EQ(ToIso8601(*est), "2002-10-02T15:00:00Z");

    // No weekday, no seconds
    const auto compact = ParseRfc822("02 Oct 2002 15:00 UTC");
    ASSERT_TRUE(compact.has_value()) << compact.error().message;
    EXPECT_EQ(ToIso8601(*compact), "2002-10-02T15:00:00Z");

    // 2-digit year < 50 -> 20xx; >= 50 -> 19xx
    const auto y2k_after = ParseRfc822("Mon, 5 jan 26 09:30:00 +0000");
    ASSERT_TRUE(y2k_after.has_value()) << y2k_after.error().message;
    EXPECT_EQ(ToIso8601(*y2k_after), "2026-01-05T09:30:00Z");

    const auto y2k_before = ParseRfc822("Sun, 31 Dec 99 23:59:59 GMT");
    ASSERT_TRUE(y2k_before.has_value()) << y2k_before.error().message;
    EXPECT_EQ(ToIso8601(*y2k_before), "1999-12-31T23:59:59Z");
}

TEST(TimeTests, ParseRfc822AcceptsIso8601Variants)
{
    const auto z = ParseRfc822("2026-11-14T09:30:00Z");
    ASSERT_TRUE(z.has_value()) << z.error().message;
    EXPECT_EQ(ToIso8601(*z), "2026-11-14T09:30:00Z");

    const auto offset = ParseRfc822("2026-11-14T09:30:00+05:30");
    ASSERT_TRUE(offset.has_value()) << offset.error().message;
    EXPECT_EQ(ToIso8601(*offset), "2026-11-14T04:00:00Z");

    const auto neg = ParseRfc822("2026-11-14T09:30:00-05:00");
    ASSERT_TRUE(neg.has_value()) << neg.error().message;
    EXPECT_EQ(ToIso8601(*neg), "2026-11-14T14:30:00Z");
}

TEST(TimeTests, ParseRfc822RejectsInvalid)
{
    EXPECT_FALSE(ParseRfc822("").has_value());
    EXPECT_FALSE(ParseRfc822("not a date").has_value());
    EXPECT_FALSE(ParseRfc822("32 Jan 2026 00:00:00 GMT").has_value());
    EXPECT_FALSE(ParseRfc822("01 Foo 2026 00:00:00 GMT").has_value());
    EXPECT_FALSE(ParseRfc822("01 Jan 2026 00:00:00 XYZ").has_value());
    EXPECT_FALSE(ParseRfc822("01 Jan 2026 00:00:00 +9900").has_value());
}
