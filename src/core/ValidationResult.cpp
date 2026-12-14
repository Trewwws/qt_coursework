#include "core/ValidationResult.hpp"

namespace phonebook::core {

void ValidationResult::addError(const std::string& field, const std::string& message) {
    isValid = false;
    if (fieldErrors.find(field) == fieldErrors.end()) {
        fieldErrors.emplace(field, message);
    }
}

void ValidationResult::merge(const ValidationResult& other) {
    for (const auto& [field, message] : other.fieldErrors) {
        addError(field, message);
    }
}

}
