#include "app/RepositoryFactory.hpp"

#include "storage/file/FileContactRepository.hpp"

#ifdef PHONEBOOK_ENABLE_POSTGRES
#include "storage/postgres/PostgresContactRepository.hpp"
#endif

#include <stdexcept>

namespace phonebook::app {

std::unique_ptr<core::IContactRepository> RepositoryFactory::create(const AppConfig& config) {
    switch (config.storageType) {
    case StorageType::File:
        return std::make_unique<storage::FileContactRepository>(config.filePath);

    case StorageType::Postgres:
#ifdef PHONEBOOK_ENABLE_POSTGRES
        return std::make_unique<storage::PostgresContactRepository>(
            storage::PostgresConnectionConfig{
                config.dbHost,
                config.dbPort,
                config.dbName,
                config.dbUser,
                config.dbPassword
            });
#else
        throw std::runtime_error(
            "Поддержка PostgreSQL отключена при сборке. "
            "Пересоберите проект с опцией -DPHONEBOOK_ENABLE_POSTGRES=ON.");
#endif
    }

    throw std::runtime_error("Неизвестный тип хранилища.");
}

}
