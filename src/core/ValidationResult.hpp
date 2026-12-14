#pragma once

#include <map>
#include <string>

namespace phonebook::core {

struct ValidationResult {
    bool isValid = true;
    std::map<std::string, std::string> fieldErrors;

    void addError(const std::string& field, const std::string& message);
    void merge(const ValidationResult& other);
};

}
