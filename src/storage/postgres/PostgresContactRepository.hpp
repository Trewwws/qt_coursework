#pragma once

#include "core/IContactRepository.hpp"

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>

struct pg_conn;

namespace phonebook::storage {

struct PostgresConnectionConfig {
    std::string host = "localhost";
    int port = 5432;
    std::string dbName = "phonebook";
    std::string user = "postgres";
    std::string password;
};

class PostgresContactRepository final : public core::IContactRepository {
public:
    explicit PostgresContactRepository(PostgresConnectionConfig config);
    ~PostgresContactRepository() override;

    PostgresContactRepository(const PostgresContactRepository&) = delete;
    PostgresContactRepository& operator=(const PostgresContactRepository&) = delete;

    std::vector<core::Contact> getAll() const override;
    std::optional<core::Contact> getById(std::uint64_t id) const override;
    core::Contact add(const core::Contact& contact) override;
    bool update(const core::Contact& contact) override;
    bool remove(std::uint64_t id) override;

private:
    struct ConnDeleter {
        void operator()(pg_conn* conn) const;
    };

    PostgresConnectionConfig config_;
    mutable std::unique_ptr<pg_conn, ConnDeleter> conn_;
    mutable std::mutex mutex_;

    void connect() const;
    void ensureConnected() const;
    void ensureSchema();
};

}
