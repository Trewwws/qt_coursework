#include "app/ConfigLoader.hpp"

#include "core/Json.hpp"
#include "core/TextUtils.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace phonebook::app {

namespace {

StorageType parseStorageType(const std::string& raw) {
    const std::string normalized = core::text::toLowerUtf8(core::text::trim(raw));
    if (normalized == "file") {
        return StorageType::File;
    }
    if (normalized == "postgres") {
        return StorageType::Postgres;
    }
    throw std::runtime_error("Неизвестный тип хранилища '" + raw +
                             "'. Допустимые значения: file, postgres.");
}

std::optional<std::string> takeOptionValue(int& index, int argc, char* argv[],
                                           std::string_view flag) {
    const std::string_view arg = argv[index];
    if (arg == flag) {
        if (index + 1 >= argc) {
            throw std::runtime_error("Для аргумента '" + std::string(flag) +
                                     "' не указано значение.");
        }
        return std::string(argv[++index]);
    }
    const std::string prefix = std::string(flag) + "=";
    if (arg.size() > prefix.size() && arg.compare(0, prefix.size(), prefix) == 0) {
        return std::string(arg.substr(prefix.size()));
    }
    return std::nullopt;
}

}

AppConfig ConfigLoader::loadFromFile(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) {
        throw std::runtime_error("Не удалось открыть файл конфигурации: " + path);
    }

    std::ostringstream buffer;
    buffer << ifs.rdbuf();
    if (ifs.bad()) {
        throw std::runtime_error("Ошибка чтения файла конфигурации: " + path);
    }

    const core::JsonValue root = core::JsonValue::parse(buffer.str());
    if (!root.isObject()) {
        throw std::runtime_error("Корень файла конфигурации должен быть JSON-объектом: " + path);
    }

    AppConfig config;

    if (const core::JsonValue* storageVal = root.find("storage"); storageVal != nullptr) {
        if (!storageVal->isString()) {
            throw std::runtime_error("Поле 'storage' в конфигурации должно быть строкой.");
        }
        config.storageType = parseStorageType(storageVal->asString());
    }

    if (const core::JsonValue* fileVal = root.find("file"); fileVal != nullptr) {
        if (!fileVal->isObject()) {
            throw std::runtime_error("Секция 'file' в конфигурации должна быть объектом.");
        }
        if (const core::JsonValue* pathVal = fileVal->find("path"); pathVal != nullptr) {
            if (!pathVal->isString() || core::text::trim(pathVal->asString()).empty()) {
                throw std::runtime_error("Поле 'file.path' должно быть непустой строкой.");
            }
            config.filePath = core::text::trim(pathVal->asString());
        }
    }

    if (const core::JsonValue* pgVal = root.find("postgres"); pgVal != nullptr) {
        if (!pgVal->isObject()) {
            throw std::runtime_error("Секция 'postgres' в конфигурации должна быть объектом.");
        }
        if (const core::JsonValue* hostVal = pgVal->find("host"); hostVal != nullptr) {
            if (!hostVal->isString()) {
                throw std::runtime_error("Поле 'postgres.host' должно быть строкой.");
            }
            config.dbHost = hostVal->asString();
        }
        if (const core::JsonValue* portVal = pgVal->find("port"); portVal != nullptr) {
            if (!portVal->isInt64() || portVal->asInt64() < 1 || portVal->asInt64() > 65535) {
                throw std::runtime_error("Поле 'postgres.port' должно быть числом от 1 до 65535.");
            }
            config.dbPort = static_cast<int>(portVal->asInt64());
        }
        if (const core::JsonValue* dbVal = pgVal->find("dbname"); dbVal != nullptr) {
            if (!dbVal->isString()) {
                throw std::runtime_error("Поле 'postgres.dbname' должно быть строкой.");
            }
            config.dbName = dbVal->asString();
        }
        if (const core::JsonValue* userVal = pgVal->find("user"); userVal != nullptr) {
            if (!userVal->isString()) {
                throw std::runtime_error("Поле 'postgres.user' должно быть строкой.");
            }
            config.dbUser = userVal->asString();
        }
        if (const core::JsonValue* passVal = pgVal->find("password"); passVal != nullptr) {
            if (!passVal->isString()) {
                throw std::runtime_error("Поле 'postgres.password' должно быть строкой.");
            }
            config.dbPassword = passVal->asString();
        }
    }

    return config;
}

AppConfig ConfigLoader::applyCliArgs(AppConfig config, int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        if (const auto configPath = takeOptionValue(i, argc, argv, "--config"); configPath.has_value()) {
            continue;
        }
        if (const auto storage = takeOptionValue(i, argc, argv, "--storage"); storage.has_value()) {
            config.storageType = parseStorageType(*storage);
            continue;
        }
        if (const auto filePath = takeOptionValue(i, argc, argv, "--file"); filePath.has_value()) {
            const std::string trimmed = core::text::trim(*filePath);
            if (trimmed.empty()) {
                throw std::runtime_error("Путь к файлу для '--file' не может быть пустым.");
            }
            config.filePath = trimmed;
            continue;
        }
        const std::string_view arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            continue;
        }
        throw std::runtime_error("Неизвестный аргумент командной строки: " + std::string(arg));
    }
    return config;
}

AppConfig ConfigLoader::resolveConfig(int argc, char* argv[], const std::string& defaultConfigPath) {
    std::optional<std::string> explicitConfigPath;
    for (int i = 1; i < argc; ++i) {
        if (const auto val = takeOptionValue(i, argc, argv, "--config"); val.has_value()) {
            explicitConfigPath = *val;
        }
    }

    AppConfig config;
    if (explicitConfigPath.has_value()) {
        config = loadFromFile(*explicitConfigPath);
    } else if (!defaultConfigPath.empty() && std::filesystem::exists(defaultConfigPath)) {
        config = loadFromFile(defaultConfigPath);
    }

    return applyCliArgs(std::move(config), argc, argv);
}

bool ConfigLoader::hasHelpFlag(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            return true;
        }
    }
    return false;
}

}
