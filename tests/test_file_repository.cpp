#include "TestFramework.hpp"

#include "storage/file/FileContactRepository.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

namespace fs = std::filesystem;
using namespace phonebook::core;
using namespace phonebook::storage;

struct TempDirGuard {
    fs::path dir;

    explicit TempDirGuard(const std::string& prefix) {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        dir = fs::temp_directory_path() / (prefix + "_" + std::to_string(stamp));
        fs::create_directories(dir);
    }

    ~TempDirGuard() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

}

TEST_CASE("FileContactRepository: persistence, nested dir creation, and monotonic IDs") {
    TempDirGuard tmp("pb_repo_test");
    const fs::path dataFile = tmp.dir / "nested" / "contacts.json";

    {
        FileContactRepository repo(dataFile.string());
        CHECK(repo.getAll().empty());

        Contact c1;
        c1.firstName = "Иван";
        c1.lastName = "Иванов";
        c1.middleName = "Иванович";
        c1.address = "г. Москва, ул. \"Мира\", д. 10\\2";
        c1.birthDate = Date{15, 3, 1995};
        c1.email = "ivanov@mail.ru";
        c1.phones = {
            PhoneNumber{PhoneType::Work, "+7(812)123-45-67"},
            PhoneNumber{PhoneType::Home, "88127654321"}
        };

        Contact c2;
        c2.firstName = "Анна";
        c2.lastName = "Петрова";
        c2.email = "anna@example";
        c2.phones = {PhoneNumber{PhoneType::Service, "+78120001122"}};

        const Contact saved1 = repo.add(c1);
        const Contact saved2 = repo.add(c2);
        CHECK_EQ(saved1.id, static_cast<std::uint64_t>(1));
        CHECK_EQ(saved2.id, static_cast<std::uint64_t>(2));

        CHECK(repo.remove(saved2.id));
        CHECK(!repo.remove(saved2.id));

        Contact updated1 = saved1;
        updated1.middleName = "Сергеевич";
        CHECK(repo.update(updated1));
    }

    FileContactRepository reloaded(dataFile.string());
    const auto all = reloaded.getAll();
    REQUIRE_EQ(all.size(), static_cast<std::size_t>(1));
    CHECK_EQ(all[0].id, static_cast<std::uint64_t>(1));
    CHECK_EQ(all[0].middleName, std::string("Сергеевич"));
    CHECK_EQ(all[0].address, std::string("г. Москва, ул. \"Мира\", д. 10\\2"));
    CHECK(all[0].birthDate == Date{15, 3, 1995});
    REQUIRE_EQ(all[0].phones.size(), static_cast<std::size_t>(2));
    CHECK_EQ(all[0].phones[0].type, PhoneType::Work);
    CHECK_EQ(all[0].phones[1].type, PhoneType::Home);

    Contact c3;
    c3.firstName = "Олег";
    c3.lastName = "Смирнов";
    c3.email = "oleg@mail.ru";
    c3.phones = {PhoneNumber{PhoneType::Work, "+7(812)999-88-77"}};
    const Contact saved3 = reloaded.add(c3);
    CHECK_EQ(saved3.id, static_cast<std::uint64_t>(3));

    CHECK(!fs::exists(dataFile.string() + ".tmp"));
}

TEST_CASE("FileContactRepository: throws on corrupted JSON") {
    TempDirGuard tmp("pb_repo_corrupt");
    const fs::path badFile = tmp.dir / "bad.json";

    {
        std::ofstream ofs(badFile);
        ofs << "{ not valid json ";
    }

    CHECK_THROWS(FileContactRepository{badFile.string()});
}
