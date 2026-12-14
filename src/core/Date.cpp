#include "core/Date.hpp"

#include "core/TextUtils.hpp"

#include <cstdio>
#include <ctime>
#include <regex>
#include <tuple>

namespace phonebook::core {

bool Date::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int Date::daysInMonth(int year, int month) {
    switch (month) {
    case 1:
    case 3:
    case 5:
    case 7:
    case 8:
    case 10:
    case 12:
        return 31;
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    case 2:
        return isLeapYear(year) ? 29 : 28;
    default:
        return 0;
    }
}

bool Date::isValidCalendarDate() const {
    if (year < 1 || year > 9999) {
        return false;
    }
    if (month < 1 || month > 12) {
        return false;
    }
    const int maxDay = daysInMonth(year, month);
    return day >= 1 && day <= maxDay;
}

bool Date::isBefore(const Date& referenceDate) const {
    return isValidCalendarDate() && referenceDate.isValidCalendarDate() && *this < referenceDate;
}

bool Date::isBeforeToday() const {
    return isBefore(today());
}

Date Date::today() {
    const std::time_t now = std::time(nullptr);
    std::tm localTm{};
#ifdef _WIN32
    localtime_s(&localTm, &now);
#else
    localtime_r(&now, &localTm);
#endif
    return Date{
        localTm.tm_mday,
        localTm.tm_mon + 1,
        localTm.tm_year + 1900
    };
}

std::optional<Date> Date::fromString(const std::string& str) {
    static const std::regex kPattern(R"(^(\d{2})\.(\d{2})\.(\d{4})$)");
    const std::string trimmed = text::trim(str);
    std::smatch match;
    if (!std::regex_match(trimmed, match, kPattern)) {
        return std::nullopt;
    }

    const Date candidate{
        std::stoi(match[1].str()),
        std::stoi(match[2].str()),
        std::stoi(match[3].str())
    };
    if (!candidate.isValidCalendarDate()) {
        return std::nullopt;
    }
    return candidate;
}

std::optional<Date> Date::fromIsoString(const std::string& str) {
    static const std::regex kIsoPattern(R"(^(\d{4})-(\d{2})-(\d{2})$)");
    const std::string trimmed = text::trim(str);
    std::smatch match;
    if (!std::regex_match(trimmed, match, kIsoPattern)) {
        return std::nullopt;
    }

    const Date candidate{
        std::stoi(match[3].str()),
        std::stoi(match[2].str()),
        std::stoi(match[1].str())
    };
    if (!candidate.isValidCalendarDate()) {
        return std::nullopt;
    }
    return candidate;
}

std::string Date::toString() const {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d.%02d.%04d", day, month, year);
    return std::string(buf);
}

std::string Date::toIsoString() const {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", year, month, day);
    return std::string(buf);
}

bool Date::operator==(const Date& other) const {
    return std::tie(year, month, day) == std::tie(other.year, other.month, other.day);
}

bool Date::operator!=(const Date& other) const {
    return !(*this == other);
}

bool Date::operator<(const Date& other) const {
    return std::tie(year, month, day) < std::tie(other.year, other.month, other.day);
}

bool Date::operator<=(const Date& other) const {
    return !(*this > other);
}

bool Date::operator>(const Date& other) const {
    return other < *this;
}

bool Date::operator>=(const Date& other) const {
    return !(*this < other);
}

}
