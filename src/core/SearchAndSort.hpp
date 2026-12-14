#pragma once

#include "core/Date.hpp"
#include "core/PhoneType.hpp"

#include <optional>
#include <string>

namespace phonebook::core {

enum class ContactSortField {
    LastName,
    FirstName,
    MiddleName,
    Address,
    BirthDate,
    Email,
    PrimaryPhone
};

enum class SortOrder {
    Ascending,
    Descending
};

struct SortCriteria {
    ContactSortField field = ContactSortField::LastName;
    SortOrder order = SortOrder::Ascending;
};

struct ContactSearchCriteria {
    std::string generalQuery;
    std::string firstName;
    std::string lastName;
    std::string middleName;
    std::string address;
    std::string email;
    std::string phone;
    std::optional<PhoneType> phoneType;
    std::optional<Date> birthDate;

    bool isEmpty() const {
        return generalQuery.empty() && firstName.empty() && lastName.empty()
            && middleName.empty() && address.empty() && email.empty()
            && phone.empty() && !phoneType.has_value() && !birthDate.has_value();
    }
};

}
