#include "app/ConfigLoader.hpp"
#include "app/RepositoryFactory.hpp"
#include "cli/CliApp.hpp"
#include "core/PhoneBookService.hpp"

#include <exception>
#include <iostream>

namespace {

void printUsage(const char* programName) {
    std::cout << "Использование: " << programName << " [параметры]\n"
              << "Параметры:\n"
              << "  --config <путь>          Путь к JSON-файлу конфигурации (по умолчанию config/config.json)\n"
              << "  --storage <file|postgres> Режим хранилища (file или postgres)\n"
              << "  --file <путь>            Путь к файлу контактов (по умолчанию data/contacts.json)\n"
              << "  -h, --help               Показать эту справку\n";
}

}

int main(int argc, char* argv[]) {
    if (phonebook::app::ConfigLoader::hasHelpFlag(argc, argv)) {
        printUsage(argc > 0 ? argv[0] : "phonebook_cli");
        return 0;
    }

    try {
        const phonebook::app::AppConfig config =
            phonebook::app::ConfigLoader::resolveConfig(argc, argv);

        auto repository = phonebook::app::RepositoryFactory::create(config);
        phonebook::core::PhoneBookService service(std::move(repository));

        const std::string storageDesc =
            config.storageType == phonebook::app::StorageType::File
                ? ("Файл: " + config.filePath)
                : ("PostgreSQL: " + config.dbHost + ":" + std::to_string(config.dbPort) +
                   "/" + config.dbName);

        phonebook::cli::CliApp app(service, std::cin, std::cout, storageDesc);
        return app.run();
    } catch (const std::exception& ex) {
        std::cerr << "Ошибка запуска: " << ex.what() << "\n";
        return 1;
    }
}
