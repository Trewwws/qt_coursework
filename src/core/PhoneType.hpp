#pragma once

#include <optional>
#include <string>

namespace phonebook::core {

enum class PhoneType {
    Work,
    Home,
    Service
};

struct PhoneNumber {
    PhoneType type = PhoneType::Work;
    std::string number;

    bool operator==(const PhoneNumber& other) const;
    bool operator!=(const PhoneNumber& other) const;
};

std::string phoneTypeToString(PhoneType type);

std::string phoneTypeToDisplayString(PhoneType type);

std::optional<PhoneType> phoneTypeFromString(const std::string& value);

}
