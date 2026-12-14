#pragma once

#include <optional>
#include <string>

namespace phonebook::core {

struct Date {
    int day = 0;
    int month = 0;
    int year = 0;

    bool isValidCalendarDate() const;
    bool isBefore(const Date& referenceDate) const;
    bool isBeforeToday() const;

    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);
    static Date today();

    static std::optional<Date> fromString(const std::string& str);

    static std::optional<Date> fromIsoString(const std::string& str);

    std::string toString() const;

    std::string toIsoString() const;

    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const;
    bool operator<(const Date& other) const;
    bool operator<=(const Date& other) const;
    bool operator>(const Date& other) const;
    bool operator>=(const Date& other) const;
};

}
