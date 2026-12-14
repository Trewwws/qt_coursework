#include "core/PhoneType.hpp"

#include "core/TextUtils.hpp"

namespace phonebook::core {

bool PhoneNumber::operator==(const PhoneNumber& other) const {
    return type == other.type && number == other.number;
}

bool PhoneNumber::operator!=(const PhoneNumber& other) const {
    return !(*this == other);
}

std::string phoneTypeToString(PhoneType type) {
    switch (type) {
    case PhoneType::Work:
        return "work";
    case PhoneType::Home:
        return "home";
    case PhoneType::Service:
        return "service";
    }
    return "work";
}

std::string phoneTypeToDisplayString(PhoneType type) {
    switch (type) {
    case PhoneType::Work:
        return "Рабочий";
    case PhoneType::Home:
        return "Домашний";
    case PhoneType::Service:
        return "Служебный";
    }
    return "Рабочий";
}

std::optional<PhoneType> phoneTypeFromString(const std::string& value) {
    const std::string normalized = text::toLowerUtf8(text::trim(value));
    if (normalized == "work" || normalized == "рабочий" || normalized == "1") {
        return PhoneType::Work;
    }
    if (normalized == "home" || normalized == "домашний" || normalized == "2") {
        return PhoneType::Home;
    }
    if (normalized == "service" || normalized == "служебный" || normalized == "3") {
        return PhoneType::Service;
    }
    return std::nullopt;
}

}
