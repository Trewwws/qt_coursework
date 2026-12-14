#pragma once

#include <string>

namespace phonebook::app {

enum class StorageType {
    File,
    Postgres
};

struct AppConfig {
    StorageType storageType = StorageType::File;
    std::string filePath = "data/contacts.json";
    std::string dbHost = "localhost";
    int dbPort = 5432;
    std::string dbName = "phonebook";
    std::string dbUser = "postgres";
    std::string dbPassword;
};

}
