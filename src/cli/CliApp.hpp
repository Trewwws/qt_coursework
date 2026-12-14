#pragma once

#include "core/PhoneBookService.hpp"

#include <cstdint>
#include <functional>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace phonebook::cli {

class CliApp {
public:
    CliApp(core::PhoneBookService& service,
           std::istream& in = std::cin,
           std::ostream& out = std::cout,
           std::string storageDescription = {});

    int run();

private:
    core::PhoneBookService& service_;
    std::istream& in_;
    std::ostream& out_;
    std::string storageDescription_;

    void printMainMenu() const;
    void handleListAll();
    void handleSearch();
    void handleSort();
    void handleAdd();
    void handleEdit();
    void handleDelete();

    void printContacts(const std::vector<core::Contact>& contacts) const;
    void printContactCard(const core::Contact& contact) const;
    void printValidationErrors(const core::ValidationResult& result) const;

    bool readLine(const std::string& prompt, std::string& outValue);
    std::optional<std::uint64_t> readId(const std::string& prompt);
    std::optional<core::PhoneType> promptPhoneType(bool allowSkip);
    std::optional<core::PhoneNumber> promptPhoneNumber();

    bool promptTextField(const std::string& label,
                         const std::function<bool(const std::string&)>& validator,
                         const std::string& errorHint,
                         std::string& outValue);
    bool promptBirthDate(std::optional<core::Date>& outDate, bool allowEmpty);
};

}
