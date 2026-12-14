#pragma once

#include "core/IContactRepository.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace phonebook::storage {

class FileContactRepository final : public core::IContactRepository {
public:
    explicit FileContactRepository(std::string filePath);

    std::vector<core::Contact> getAll() const override;
    std::optional<core::Contact> getById(std::uint64_t id) const override;
    core::Contact add(const core::Contact& contact) override;
    bool update(const core::Contact& contact) override;
    bool remove(std::uint64_t id) override;

    const std::string& filePath() const;

private:
    std::string filePath_;
    std::vector<core::Contact> cache_;
    std::uint64_t nextId_ = 1;

    void loadFromFile();
    void saveToFile() const;
};

}
