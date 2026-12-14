#include "core/ContactValidator.hpp"

#include "core/TextUtils.hpp"

#include <locale>
#include <regex>

namespace phonebook::core {

namespace {

std::wregex makeClassicWRegex(const wchar_t* pattern) {
    std::wregex rx;
    rx.imbue(std::locale::classic());
    rx.assign(pattern, std::regex_constants::ECMAScript);
    return rx;
}

std::regex makeClassicRegex(const char* pattern) {
    std::regex rx;
    rx.imbue(std::locale::classic());
    rx.assign(pattern, std::regex_constants::ECMAScript);
    return rx;
}

const std::wregex& nameRegex() {
    static const std::wregex kRegex = makeClassicWRegex(
        L"^[A-Za-z\u0410-\u042F\u0430-\u044F\u0401\u0451]"
        L"(?:[A-Za-z\u0410-\u042F\u0430-\u044F\u0401\u04510-9 -]*"
        L"[A-Za-z\u0410-\u042F\u0430-\u044F\u0401\u04510-9])?$");
    return kRegex;
}

const std::wregex& addressRegex() {
    static const std::wregex kRegex = makeClassicWRegex(
        L"^[A-Za-z\u0410-\u042F\u0430-\u044F\u0401\u04510-9 .,/#()\u2116-]+$");
    return kRegex;
}

const std::regex& phoneRegex() {
    static const std::regex kRegex = makeClassicRegex(
        R"(^(\+7|8)(\d{10}|\(\d{3}\)(\d{7}|\d{3}-\d{2}-\d{2}))$)");
    return kRegex;
}

const std::regex& emailRegex() {
    static const std::regex kRegex = makeClassicRegex(
        R"(^[A-Za-z0-9]+@[A-Za-z0-9]+(?:\.[A-Za-z0-9]+)*$)");
    return kRegex;
}

const std::regex& emailAroundAtSpacesRegex() {
    static const std::regex kRegex = makeClassicRegex(R"([ \t]*@[ \t]*)");
    return kRegex;
}

}

std::string ContactValidator::normalizeSpaces(const std::string& text) {
    return text::normalizeSpaces(text);
}

std::string ContactValidator::normalizeEmail(const std::string& email) {
    const std::string trimmed = text::trim(email);
    return std::regex_replace(trimmed, emailAroundAtSpacesRegex(), "@");
}

bool ContactValidator::validateNamePart(const std::string& value, bool required) {
    const std::string normalized = normalizeSpaces(value);
    if (normalized.empty()) {
        return !required;
    }

    const auto wideOpt = text::utf8ToWString(normalized);
    if (!wideOpt.has_value()) {
        return false;
    }
    return std::regex_match(*wideOpt, nameRegex());
}

bool ContactValidator::validatePhone(const std::string& phone) {
    const std::string normalized = normalizeSpaces(phone);
    if (normalized.empty()) {
        return false;
    }
    return std::regex_match(normalized, phoneRegex());
}

bool ContactValidator::validateEmail(const std::string& email) {
    const std::string normalized = normalizeEmail(email);
    if (normalized.empty()) {
        return false;
    }
    return std::regex_match(normalized, emailRegex());
}

bool ContactValidator::validateBirthDate(const Date& date) {
    return date.isValidCalendarDate() && date.isBeforeToday();
}

bool ContactValidator::validateBirthDate(const std::string& dateText, bool required) {
    const std::string normalized = normalizeSpaces(dateText);
    if (normalized.empty()) {
        return !required;
    }
    const auto parsed = Date::fromString(normalized);
    return parsed.has_value() && parsed->isBeforeToday();
}

bool ContactValidator::validateAddress(const std::string& address) {
    const std::string normalized = normalizeSpaces(address);
    if (normalized.empty()) {
        return true;
    }

    const auto wideOpt = text::utf8ToWString(normalized);
    if (!wideOpt.has_value()) {
        return false;
    }
    return std::regex_match(*wideOpt, addressRegex());
}

Contact ContactValidator::normalizeContact(const Contact& contact) {
    Contact normalized = contact;
    normalized.firstName = normalizeSpaces(contact.firstName);
    normalized.lastName = normalizeSpaces(contact.lastName);
    normalized.middleName = normalizeSpaces(contact.middleName);
    normalized.address = normalizeSpaces(contact.address);
    normalized.email = normalizeEmail(contact.email);

    for (auto& phone : normalized.phones) {
        phone.number = normalizeSpaces(phone.number);
    }
    return normalized;
}

ValidationResult ContactValidator::validateContact(const Contact& contact) const {
    const Contact normalized = normalizeContact(contact);
    ValidationResult result;

    if (!validateNamePart(normalized.lastName, true)) {
        result.addError(
            "lastName",
            "Фамилия обязательна, должна начинаться с буквы, не заканчиваться дефисом "
            "и содержать только буквы, цифры, пробел и дефис.");
    }

    if (!validateNamePart(normalized.firstName, true)) {
        result.addError(
            "firstName",
            "Имя обязательно, должно начинаться с буквы, не заканчиваться дефисом "
            "и содержать только буквы, цифры, пробел и дефис.");
    }

    if (!validateNamePart(normalized.middleName, false)) {
        result.addError(
            "middleName",
            "Отчество должно начинаться с буквы, не заканчиваться дефисом "
            "и содержать только буквы, цифры, пробел и дефис.");
    }

    if (!validateAddress(normalized.address)) {
        result.addError(
            "address",
            "Адрес может содержать только буквы, цифры, пробелы и знаки: . , - / № # ( ).");
    }

    if (normalized.birthDate.has_value() && !validateBirthDate(*normalized.birthDate)) {
        result.addError(
            "birthDate",
            "Дата рождения должна быть корректной календарной датой строго меньше сегодняшней.");
    }

    if (!validateEmail(normalized.email)) {
        result.addError(
            "email",
            "E-mail должен быть вида имя@домен (латинские буквы и цифры, домен можно через точку).");
    }

    if (normalized.phones.empty()) {
        result.addError("phones", "Необходимо указать хотя бы один номер телефона.");
    } else {
        for (std::size_t i = 0; i < normalized.phones.size(); ++i) {
            if (!validatePhone(normalized.phones[i].number)) {
                result.addError(
                    "phones[" + std::to_string(i) + "]",
                    "Номер телефона должен соответствовать одному из форматов: "
                    "+78121234567, 88121234567, +7(812)1234567, 8(812)1234567, "
                    "+7(812)123-45-67 или 8(812)123-45-67.");
            }
        }
    }

    return result;
}

}
