#include "app/ConfigLoader.hpp"
#include "app/RepositoryFactory.hpp"
#include "core/PhoneBookService.hpp"
#include "gui/MainWindow.hpp"

#include <QApplication>
#include <QMessageBox>
#include <QString>

#include <exception>
#include <iostream>
#include <string>

namespace {

void printUsage(const char* programName) {
    std::cout << "Использование: " << programName << " [параметры]\n"
              << "Параметры:\n"
              << "  --config <путь>           Путь к JSON-файлу конфигурации (по умолчанию config/config.json)\n"
              << "  --storage <file|postgres> Режим хранилища (file или postgres)\n"
              << "  --file <путь>             Путь к файлу контактов (по умолчанию data/contacts.json)\n"
              << "  -h, --help                Показать эту справку\n";
}

std::string formatStorageDescription(const phonebook::app::AppConfig& config) {
    if (config.storageType == phonebook::app::StorageType::File) {
        return "Файл: " + config.filePath;
    }
    return "PostgreSQL: " + config.dbHost + ":" + std::to_string(config.dbPort) +
           "/" + config.dbName;
}

}

int main(int argc, char* argv[]) {
    if (phonebook::app::ConfigLoader::hasHelpFlag(argc, argv)) {
        printUsage(argc > 0 ? argv[0] : "phonebook_gui");
        return 0;
    }

    QApplication app(argc, argv);
    app.setApplicationName("PhoneBook");
    app.setOrganizationName("Coursework");

    try {
        const phonebook::app::AppConfig config =
            phonebook::app::ConfigLoader::resolveConfig(argc, argv);

        auto repository = phonebook::app::RepositoryFactory::create(config);
        phonebook::core::PhoneBookService service(std::move(repository));

        phonebook::gui::MainWindow window(
            service,
            QString::fromStdString(formatStorageDescription(config)));
        window.show();

        return app.exec();
    } catch (const std::exception& ex) {
        const QString errorText = QString::fromUtf8(ex.what());
        std::cerr << "Ошибка запуска: " << ex.what() << "\n";
        QMessageBox::critical(nullptr, "Ошибка запуска", errorText);
        return 1;
    }
}
