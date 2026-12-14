#pragma once

#include "core/Contact.hpp"

#include <cstdint>
#include <optional>
#include <vector>

namespace phonebook::core {

class IContactRepository {
public:
    virtual ~IContactRepository() = default;

    virtual std::vector<Contact> getAll() const = 0;
    virtual std::optional<Contact> getById(std::uint64_t id) const = 0;
    virtual Contact add(const Contact& contact) = 0;
    virtual bool update(const Contact& contact) = 0;
    virtual bool remove(std::uint64_t id) = 0;
};

}
