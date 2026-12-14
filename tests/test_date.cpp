#include "TestFramework.hpp"

#include "core/Date.hpp"

using phonebook::core::Date;

TEST_CASE("Date: leap years and days in month") {
    CHECK(Date::isLeapYear(2000));
    CHECK(Date::isLeapYear(2024));
    CHECK(Date::isLeapYear(1600));
    CHECK(!Date::isLeapYear(1900));
    CHECK(!Date::isLeapYear(2023));

    CHECK_EQ(Date::daysInMonth(2024, 2), 29);
    CHECK_EQ(Date::daysInMonth(2023, 2), 28);
    CHECK_EQ(Date::daysInMonth(1900, 2), 28);
    CHECK_EQ(Date::daysInMonth(2000, 2), 29);
    CHECK_EQ(Date::daysInMonth(2024, 4), 30);
    CHECK_EQ(Date::daysInMonth(2024, 12), 31);
    CHECK_EQ(Date::daysInMonth(2024, 0), 0);
    CHECK_EQ(Date::daysInMonth(2024, 13), 0);
}

TEST_CASE("Date: calendar validation and parsing") {
    CHECK((Date{29, 2, 2024}.isValidCalendarDate()));
    CHECK(!(Date{29, 2, 2023}.isValidCalendarDate()));
    CHECK(!(Date{29, 2, 1900}.isValidCalendarDate()));
    CHECK(!(Date{31, 4, 2022}.isValidCalendarDate()));
    CHECK(!(Date{0, 1, 2022}.isValidCalendarDate()));
    CHECK(!(Date{1, 13, 2022}.isValidCalendarDate()));
    CHECK(!(Date{1, 1, 0}.isValidCalendarDate()));

    const auto d1 = Date::fromString("05.03.1995");
    REQUIRE(d1.has_value());
    CHECK_EQ(d1->day, 5);
    CHECK_EQ(d1->month, 3);
    CHECK_EQ(d1->year, 1995);
    CHECK_EQ(d1->toString(), std::string("05.03.1995"));
    CHECK_EQ(d1->toIsoString(), std::string("1995-03-05"));

    const auto d2 = Date::fromIsoString("1995-03-05");
    REQUIRE(d2.has_value());
    CHECK(*d1 == *d2);

    CHECK(!Date::fromString("5.3.1995").has_value());
    CHECK(!Date::fromString("29.02.2023").has_value());
    CHECK(!Date::fromString("1995-03-05").has_value());
    CHECK(!Date::fromIsoString("05.03.1995").has_value());
}

TEST_CASE("Date: strict before-reference and before-today checks") {
    const Date ref{14, 12, 2026};
    CHECK((Date{13, 12, 2026}.isBefore(ref)));
    CHECK(!(Date{14, 12, 2026}.isBefore(ref)));
    CHECK(!(Date{15, 12, 2026}.isBefore(ref)));

    const Date today = Date::today();
    CHECK(!today.isBeforeToday());

    const Date future{today.day, today.month, today.year + 1};
    CHECK(!future.isBeforeToday());

    const Date past{1, 1, 1990};
    CHECK(past.isBeforeToday());
}

TEST_CASE("Date: comparison operators") {
    const Date a{15, 3, 1990};
    const Date b{16, 3, 1990};
    const Date c{1, 4, 1990};
    const Date d{1, 1, 1991};

    CHECK(a < b);
    CHECK(b < c);
    CHECK(c < d);
    CHECK(a <= a);
    CHECK(d > c);
    CHECK(d >= d);
    CHECK(a != b);
}
