#pragma once

#include "app/AppConfig.hpp"
#include "core/IContactRepository.hpp"

#include <memory>

namespace phonebook::app {

class RepositoryFactory {
public:
    static std::unique_ptr<core::IContactRepository> create(const AppConfig& config);
};

}
