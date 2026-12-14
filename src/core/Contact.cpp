#include "core/Contact.hpp"

#include <tuple>

namespace phonebook::core {

std::string Contact::fullName() const {
    std::string result = lastName;
    if (!firstName.empty()) {
        if (!result.empty()) {
            result.push_back(' ');
        }
        result += firstName;
    }
    if (!middleName.empty()) {
        if (!result.empty()) {
            result.push_back(' ');
        }
        result += middleName;
    }
    return result;
}

bool Contact::operator==(const Contact& other) const {
    return std::tie(id, firstName, lastName, middleName, address, birthDate, email, phones) ==
           std::tie(other.id, other.firstName, other.lastName, other.middleName,
                    other.address, other.birthDate, other.email, other.phones);
}

bool Contact::operator!=(const Contact& other) const {
    return !(*this == other);
}

}
