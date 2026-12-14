#include "TestFramework.hpp"

#include "core/PhoneBookService.hpp"
#include "storage/postgres/PostgresContactRepository.hpp"

#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace {

using namespace phonebook::core;
using namespace phonebook::storage;

std::string envOrDefault(const char* name, const char* fallback) {
    const char* value = std::getenv(name);
    if (value == nullptr || value[0] == '\0') {
        return fallback;
    }
    return value;
}

}

TEST_CASE("PostgresContactRepository: throws cleanly on unreachable server") {
    PostgresConnectionConfig cfg;
    cfg.host = "127.0.0.1";
    cfg.port = 1;
    cfg.dbName = "phonebook";
    cfg.user = "postgres";
    cfg.password = "invalid";

    CHECK_THROWS(std::make_unique<PostgresContactRepository>(cfg));
}

TEST_CASE("PostgresContactRepository: live CRUD and transactions when enabled") {
    if (envOrDefault("PHONEBOOK_TEST_PG_ENABLE", "0") != "1") {
        return;
    }

    PostgresConnectionConfig cfg;
    cfg.host = envOrDefault("PHONEBOOK_TEST_PG_HOST", "localhost");
    cfg.port = std::stoi(envOrDefault("PHONEBOOK_TEST_PG_PORT", "5432"));
    cfg.dbName = envOrDefault("PHONEBOOK_TEST_PG_DB", "phonebook");
    cfg.user = envOrDefault("PHONEBOOK_TEST_PG_USER", "postgres");
    cfg.password = envOrDefault("PHONEBOOK_TEST_PG_PASSWORD", "");

    auto repo = std::make_unique<PostgresContactRepository>(cfg);
    PhoneBookService service(std::move(repo));

    Contact contact;
    contact.lastName = "Тестов";
    contact.firstName = "Пётр";
    contact.middleName = "Сергеевич";
    contact.address = "г. Санкт-Петербург, Невский пр., 1";
    contact.birthDate = Date{14, 2, 1992};
    contact.email = "pgtest1@example.com";
    contact.phones = {
        {PhoneType::Work, "+7(812)123-45-67"},
        {PhoneType::Home, "88127654321"}
    };

    std::uint64_t createdId = 0;
    const auto addRes = service.addContact(contact, &createdId);
    REQUIRE(addRes.isValid);
    REQUIRE(createdId > 0);

    const auto loaded = service.getContactById(createdId);
    REQUIRE(loaded.has_value());
    CHECK_EQ(loaded->lastName, std::string("Тестов"));
    CHECK_EQ(loaded->firstName, std::string("Пётр"));
    CHECK(loaded->birthDate == Date{14, 2, 1992});
    REQUIRE_EQ(loaded->phones.size(), static_cast<std::size_t>(2));
    CHECK_EQ(loaded->phones[0].type, PhoneType::Work);
    CHECK_EQ(loaded->phones[1].type, PhoneType::Home);

    Contact updated = *loaded;
    updated.birthDate = std::nullopt;
    updated.middleName.clear();
    updated.phones = {{PhoneType::Service, "+78120001122"}};

    const auto updRes = service.updateContact(updated);
    REQUIRE(updRes.isValid);

    const auto reloaded = service.getContactById(createdId);
    REQUIRE(reloaded.has_value());
    CHECK(!reloaded->birthDate.has_value());
    CHECK(reloaded->middleName.empty());
    REQUIRE_EQ(reloaded->phones.size(), static_cast<std::size_t>(1));
    CHECK_EQ(reloaded->phones[0].type, PhoneType::Service);
    CHECK_EQ(reloaded->phones[0].number, std::string("+78120001122"));

    Contact missing = updated;
    missing.id = 999999999ULL;
    CHECK(!service.updateContact(missing).isValid);
    CHECK(!service.deleteContact(999999999ULL));

    CHECK(service.deleteContact(createdId));
    CHECK(!service.getContactById(createdId).has_value());
}
