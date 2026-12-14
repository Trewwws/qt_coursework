#include "app/RepositoryFactory.hpp"

#include "storage/file/FileContactRepository.hpp"

#include <stdexcept>

namespace phonebook::app {

std::unique_ptr<core::IContactRepository> RepositoryFactory::create(const AppConfig& config) {
    switch (config.storageType) {
    case StorageType::File:
        return std::make_unique<storage::FileContactRepository>(config.filePath);

    case StorageType::Postgres:
        throw std::runtime_error(
            "Хранилище PostgreSQL не поддерживается на этапе Задачи 1 "
            "(будет добавлено в Задаче 2). Используйте '--storage file'.");
    }

    throw std::runtime_error("Неизвестный тип хранилища.");
}

}
