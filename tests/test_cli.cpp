#include "TestFramework.hpp"

#include "cli/CliApp.hpp"
#include "core/PhoneBookService.hpp"
#include "storage/file/FileContactRepository.hpp"

#include <chrono>
#include <filesystem>
#include <memory>
#include <sstream>
#include <string>

namespace {

namespace fs = std::filesystem;
using namespace phonebook::cli;
using namespace phonebook::core;
using namespace phonebook::storage;

struct TempCliDirGuard {
    fs::path dir;

    TempCliDirGuard() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        dir = fs::temp_directory_path() / ("pb_cli_test_" + std::to_string(stamp));
        fs::create_directories(dir);
    }

    ~TempCliDirGuard() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

}

TEST_CASE("CliApp: interactive add, list, search, sort, edit, and delete") {
    TempCliDirGuard tmp;
    const fs::path dataFile = tmp.dir / "cli_contacts.json";

    PhoneBookService service(std::make_unique<FileContactRepository>(dataFile.string()));

    const std::string scriptedInput =
        "4\n"
        "  Иванов  \n"
        "  Иван  \n"
        "\n"
        "15.03.1995\n"
        "  ivan1 @ mail.ru \n"
        "г. Санкт-Петербург,   ул. Мира, д. 5\n"
        "1\n"
        "bad-phone\n"
        "+7(812)123-45-67\n"
        "н\n"
        "1\n"
        "2\n"
        "1\n"
        "иванов\n"
        "3\n"
        "1\n"
        "1\n"
        "5\n"
        "1\n"
        "9\n"
        "2\n"
        "Петр\n"
        "0\n"
        "6\n"
        "1\n"
        "д\n"
        "0\n";

    std::istringstream in(scriptedInput);
    std::ostringstream out;
    CliApp app(service, in, out, "Файл: " + dataFile.string());
    const int exitCode = app.run();

    CHECK_EQ(exitCode, 0);
    const std::string text = out.str();
    CHECK(text.find("Неверный формат номера") != std::string::npos);
    CHECK(text.find("Контакт успешно добавлен (ID: 1)") != std::string::npos);
    CHECK(text.find("Иванов Иван") != std::string::npos);
    CHECK(text.find("Нельзя удалить единственный номер телефона") != std::string::npos);
    CHECK(text.find("Контакт успешно обновлен") != std::string::npos);
    CHECK(text.find("Контакт удален") != std::string::npos);
    CHECK(service.getAllContacts().empty());
}

TEST_CASE("CliApp: exits cleanly on EOF without looping") {
    TempCliDirGuard tmp;
    const fs::path dataFile = tmp.dir / "eof_contacts.json";
    PhoneBookService service(std::make_unique<FileContactRepository>(dataFile.string()));

    std::istringstream in("");
    std::ostringstream out;
    CliApp app(service, in, out);
    CHECK_EQ(app.run(), 0);
}
