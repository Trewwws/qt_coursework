#pragma once

#include "core/Date.hpp"
#include "core/PhoneType.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace phonebook::core {

struct Contact {
    std::uint64_t id = 0;
    std::string firstName;
    std::string lastName;
    std::string middleName;
    std::string address;
    std::optional<Date> birthDate;
    std::string email;
    std::vector<PhoneNumber> phones;

    std::string fullName() const;

    bool operator==(const Contact& other) const;
    bool operator!=(const Contact& other) const;
};

}
