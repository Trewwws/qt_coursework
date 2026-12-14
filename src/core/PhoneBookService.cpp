#include "core/PhoneBookService.hpp"

#include "core/TextUtils.hpp"

#include <algorithm>
#include <stdexcept>

namespace phonebook::core {

namespace {

bool matchesGeneralQuery(const Contact& contact, const std::string& rawQuery) {
    const std::string query = text::normalizeSpaces(rawQuery);
    if (query.empty()) {
        return true;
    }

    if (text::containsCaseInsensitive(contact.firstName, query) ||
        text::containsCaseInsensitive(contact.lastName, query) ||
        text::containsCaseInsensitive(contact.middleName, query) ||
        text::containsCaseInsensitive(contact.address, query) ||
        text::containsCaseInsensitive(contact.email, query)) {
        return true;
    }

    if (contact.birthDate.has_value()) {
        if (text::containsCaseInsensitive(contact.birthDate->toString(), query) ||
            text::containsCaseInsensitive(contact.birthDate->toIsoString(), query)) {
            return true;
        }
    }

    for (const auto& phone : contact.phones) {
        if (text::containsCaseInsensitive(phone.number, query) ||
            text::containsCaseInsensitive(phoneTypeToString(phone.type), query) ||
            text::containsCaseInsensitive(phoneTypeToDisplayString(phone.type), query)) {
            return true;
        }
    }

    return false;
}

bool matchesPhoneCriteria(const Contact& contact,
                          const std::string& rawPhoneQuery,
                          const std::optional<PhoneType>& phoneType) {
    const std::string phoneQuery = text::normalizeSpaces(rawPhoneQuery);
    if (phoneQuery.empty() && !phoneType.has_value()) {
        return true;
    }

    for (const auto& phone : contact.phones) {
        const bool typeMatches = !phoneType.has_value() || phone.type == *phoneType;
        const bool numberMatches =
            phoneQuery.empty() || text::containsCaseInsensitive(phone.number, phoneQuery);
        if (typeMatches && numberMatches) {
            return true;
        }
    }
    return false;
}

int compareOptionalStringsNullsLast(const std::string& lhs,
                                    const std::string& rhs,
                                    SortOrder order) {
    const bool lhsEmpty = lhs.empty();
    const bool rhsEmpty = rhs.empty();
    if (lhsEmpty || rhsEmpty) {
        if (lhsEmpty && rhsEmpty) {
            return 0;
        }
        return lhsEmpty ? 1 : -1;
    }

    const int cmp = text::compareCaseInsensitive(lhs, rhs);
    return order == SortOrder::Ascending ? cmp : -cmp;
}

int compareTieBreakers(const Contact& lhs, const Contact& rhs) {
    if (const int c = text::compareCaseInsensitive(lhs.lastName, rhs.lastName); c != 0) {
        return c;
    }
    if (const int c = text::compareCaseInsensitive(lhs.firstName, rhs.firstName); c != 0) {
        return c;
    }
    if (const int c = text::compareCaseInsensitive(lhs.middleName, rhs.middleName); c != 0) {
        return c;
    }
    if (lhs.id < rhs.id) {
        return -1;
    }
    if (lhs.id > rhs.id) {
        return 1;
    }
    return 0;
}

bool compareContactsForSort(const Contact& lhs, const Contact& rhs, const SortCriteria& criteria) {
    int cmp = 0;

    switch (criteria.field) {
    case ContactSortField::LastName:
        cmp = text::compareCaseInsensitive(lhs.lastName, rhs.lastName);
        if (criteria.order == SortOrder::Descending) {
            cmp = -cmp;
        }
        break;

    case ContactSortField::FirstName:
        cmp = text::compareCaseInsensitive(lhs.firstName, rhs.firstName);
        if (criteria.order == SortOrder::Descending) {
            cmp = -cmp;
        }
        break;

    case ContactSortField::MiddleName:
        cmp = compareOptionalStringsNullsLast(lhs.middleName, rhs.middleName, criteria.order);
        break;

    case ContactSortField::Address:
        cmp = compareOptionalStringsNullsLast(lhs.address, rhs.address, criteria.order);
        break;

    case ContactSortField::BirthDate:
        if (!lhs.birthDate.has_value() || !rhs.birthDate.has_value()) {
            if (lhs.birthDate.has_value() != rhs.birthDate.has_value()) {
                cmp = lhs.birthDate.has_value() ? -1 : 1;
            }
        } else if (*lhs.birthDate != *rhs.birthDate) {
            cmp = (*lhs.birthDate < *rhs.birthDate) ? -1 : 1;
            if (criteria.order == SortOrder::Descending) {
                cmp = -cmp;
            }
        }
        break;

    case ContactSortField::Email:
        cmp = text::compareCaseInsensitive(lhs.email, rhs.email);
        if (criteria.order == SortOrder::Descending) {
            cmp = -cmp;
        }
        break;

    case ContactSortField::PrimaryPhone: {
        const std::string lhsPhone = lhs.phones.empty() ? std::string{} : lhs.phones.front().number;
        const std::string rhsPhone = rhs.phones.empty() ? std::string{} : rhs.phones.front().number;
        cmp = compareOptionalStringsNullsLast(lhsPhone, rhsPhone, criteria.order);
        break;
    }
    }

    if (cmp != 0) {
        return cmp < 0;
    }
    return compareTieBreakers(lhs, rhs) < 0;
}

}

PhoneBookService::PhoneBookService(std::unique_ptr<IContactRepository> repository)
    : repository_(std::move(repository)) {
    if (!repository_) {
        throw std::invalid_argument("PhoneBookService requires a non-null repository");
    }
}

std::vector<Contact> PhoneBookService::getAllContacts() const {
    return repository_->getAll();
}

std::optional<Contact> PhoneBookService::getContactById(std::uint64_t id) const {
    return repository_->getById(id);
}

ValidationResult PhoneBookService::addContact(const Contact& contact, std::uint64_t* createdId) {
    const Contact normalized = ContactValidator::normalizeContact(contact);
    ValidationResult validation = validator_.validateContact(normalized);
    if (!validation.isValid) {
        return validation;
    }

    const Contact saved = repository_->add(normalized);
    if (createdId != nullptr) {
        *createdId = saved.id;
    }
    return validation;
}

ValidationResult PhoneBookService::updateContact(const Contact& contact) {
    const Contact normalized = ContactValidator::normalizeContact(contact);
    ValidationResult validation = validator_.validateContact(normalized);
    if (!validation.isValid) {
        return validation;
    }

    if (!repository_->update(normalized)) {
        validation.addError("id", "Контакт с указанным ID не найден.");
    }
    return validation;
}

bool PhoneBookService::deleteContact(std::uint64_t id) {
    return repository_->remove(id);
}

std::vector<Contact> PhoneBookService::searchContacts(const ContactSearchCriteria& criteria) const {
    const std::vector<Contact> all = repository_->getAll();
    if (criteria.isEmpty()) {
        return all;
    }

    std::vector<Contact> matched;
    for (const auto& contact : all) {
        if (matchesSearchCriteria(contact, criteria)) {
            matched.push_back(contact);
        }
    }
    return matched;
}

bool PhoneBookService::matchesSearchCriteria(const Contact& contact,
                                             const ContactSearchCriteria& criteria) {
    if (!matchesGeneralQuery(contact, criteria.generalQuery)) {
        return false;
    }

    const std::string first = text::normalizeSpaces(criteria.firstName);
    if (!first.empty() && !text::containsCaseInsensitive(contact.firstName, first)) {
        return false;
    }

    const std::string last = text::normalizeSpaces(criteria.lastName);
    if (!last.empty() && !text::containsCaseInsensitive(contact.lastName, last)) {
        return false;
    }

    const std::string middle = text::normalizeSpaces(criteria.middleName);
    if (!middle.empty() && !text::containsCaseInsensitive(contact.middleName, middle)) {
        return false;
    }

    const std::string addr = text::normalizeSpaces(criteria.address);
    if (!addr.empty() && !text::containsCaseInsensitive(contact.address, addr)) {
        return false;
    }

    const std::string mail = ContactValidator::normalizeEmail(criteria.email);
    if (!mail.empty() && !text::containsCaseInsensitive(contact.email, mail)) {
        return false;
    }

    if (!matchesPhoneCriteria(contact, criteria.phone, criteria.phoneType)) {
        return false;
    }

    if (criteria.birthDate.has_value()) {
        if (!contact.birthDate.has_value() || *contact.birthDate != *criteria.birthDate) {
            return false;
        }
    }

    return true;
}

std::vector<Contact> PhoneBookService::sortContacts(std::vector<Contact> contacts,
                                                    const SortCriteria& criteria) {
    std::stable_sort(contacts.begin(), contacts.end(),
                     [&criteria](const Contact& lhs, const Contact& rhs) {
                         return compareContactsForSort(lhs, rhs, criteria);
                     });
    return contacts;
}

}
