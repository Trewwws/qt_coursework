#pragma once

#include "core/Contact.hpp"
#include "core/ValidationResult.hpp"

#include <string>

namespace phonebook::core {

class ContactValidator {
public:
    static std::string normalizeSpaces(const std::string& text);
    static std::string normalizeEmail(const std::string& email);

    static bool validateNamePart(const std::string& value, bool required);
    static bool validatePhone(const std::string& phone);
    static bool validateEmail(const std::string& email);
    static bool validateBirthDate(const Date& date);
    static bool validateBirthDate(const std::string& dateText, bool required = false);
    static bool validateAddress(const std::string& address);

    static Contact normalizeContact(const Contact& contact);
    ValidationResult validateContact(const Contact& contact) const;
};

}
