#pragma once

#include "core/Contact.hpp"
#include "core/ContactValidator.hpp"
#include "core/IContactRepository.hpp"
#include "core/SearchAndSort.hpp"
#include "core/ValidationResult.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace phonebook::core {

class PhoneBookService {
public:
    explicit PhoneBookService(std::unique_ptr<IContactRepository> repository);

    std::vector<Contact> getAllContacts() const;
    std::optional<Contact> getContactById(std::uint64_t id) const;

    ValidationResult addContact(const Contact& contact, std::uint64_t* createdId = nullptr);
    ValidationResult updateContact(const Contact& contact);
    bool deleteContact(std::uint64_t id);

    std::vector<Contact> searchContacts(const ContactSearchCriteria& criteria) const;
    static bool matchesSearchCriteria(const Contact& contact,
                                      const ContactSearchCriteria& criteria);
    static std::vector<Contact> sortContacts(std::vector<Contact> contacts,
                                             const SortCriteria& criteria);

private:
    std::unique_ptr<IContactRepository> repository_;
    ContactValidator validator_;
};

}
