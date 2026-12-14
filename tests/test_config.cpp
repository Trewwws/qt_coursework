#include "TestFramework.hpp"

#include "app/ConfigLoader.hpp"
#include "app/RepositoryFactory.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using namespace phonebook::app;

struct TempConfigGuard {
    fs::path dir;

    TempConfigGuard() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        dir = fs::temp_directory_path() / ("pb_cfg_test_" + std::to_string(stamp));
        fs::create_directories(dir);
    }

    ~TempConfigGuard() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

}

TEST_CASE("ConfigLoader: load JSON config and apply CLI args") {
    TempConfigGuard tmp;
    const fs::path cfgPath = tmp.dir / "config.json";

    {
        std::ofstream ofs(cfgPath);
        ofs << R"({
            "storage": "file",
            "file": { "path": "custom/contacts.json" },
            "postgres": {
                "host": "db.local",
                "port": 5433,
                "dbname": "pb_db",
                "user": "pb_user",
                "password": "secret"
            }
        })";
    }

    const AppConfig loaded = ConfigLoader::loadFromFile(cfgPath.string());
    CHECK_EQ(loaded.storageType, StorageType::File);
    CHECK_EQ(loaded.filePath, std::string("custom/contacts.json"));
    CHECK_EQ(loaded.dbHost, std::string("db.local"));
    CHECK_EQ(loaded.dbPort, 5433);
    CHECK_EQ(loaded.dbName, std::string("pb_db"));
    CHECK_EQ(loaded.dbUser, std::string("pb_user"));
    CHECK_EQ(loaded.dbPassword, std::string("secret"));

    char arg0[] = "phonebook_cli";
    char arg1[] = "--config";
    std::string cfgStr = cfgPath.string();
    char arg3[] = "--file";
    char arg4[] = "override/data.json";
    std::vector<char*> argv = {arg0, arg1, cfgStr.data(), arg3, arg4};

    const AppConfig resolved = ConfigLoader::resolveConfig(static_cast<int>(argv.size()), argv.data());
    CHECK_EQ(resolved.storageType, StorageType::File);
    CHECK_EQ(resolved.filePath, std::string("override/data.json"));
}

TEST_CASE("RepositoryFactory: creates file repository and handles postgres config") {
    TempConfigGuard tmp;
    AppConfig fileCfg;
    fileCfg.storageType = StorageType::File;
    fileCfg.filePath = (tmp.dir / "contacts.json").string();

    auto repo = RepositoryFactory::create(fileCfg);
    REQUIRE(repo != nullptr);
    CHECK(repo->getAll().empty());

    AppConfig pgCfg;
    pgCfg.storageType = StorageType::Postgres;
    pgCfg.dbHost = "127.0.0.1";
    pgCfg.dbPort = 1;
    pgCfg.dbName = "nonexistent_phonebook";
    pgCfg.dbUser = "postgres";
    CHECK_THROWS(RepositoryFactory::create(pgCfg));
}
