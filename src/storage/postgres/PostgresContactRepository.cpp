#include "storage/postgres/PostgresContactRepository.hpp"

#include "core/Date.hpp"
#include "core/PhoneType.hpp"

#include <libpq-fe.h>

#include <array>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace phonebook::storage {

namespace {

struct ResultDeleter {
    void operator()(PGresult* res) const {
        if (res != nullptr) {
            PQclear(res);
        }
    }
};

using PgResultPtr = std::unique_ptr<PGresult, ResultDeleter>;

std::string formatPgError(PGconn* conn, PGresult* res, const std::string& context) {
    std::string detail;
    if (res != nullptr) {
        const char* msg = PQresultErrorMessage(res);
        if (msg != nullptr) {
            detail = msg;
        }
    }
    if (detail.empty() && conn != nullptr) {
        const char* msg = PQerrorMessage(conn);
        if (msg != nullptr) {
            detail = msg;
        }
    }
    while (!detail.empty() && (detail.back() == '\n' || detail.back() == '\r')) {
        detail.pop_back();
    }
    if (detail.empty()) {
        return context;
    }
    return context + ": " + detail;
}

PgResultPtr execCommand(PGconn* conn, const char* sql, const std::string& context) {
    PgResultPtr res(PQexec(conn, sql));
    if (!res || PQresultStatus(res.get()) != PGRES_COMMAND_OK) {
        throw std::runtime_error(formatPgError(conn, res.get(), context));
    }
    return res;
}

template <std::size_t N>
PgResultPtr execParamsQuery(PGconn* conn,
                            const char* sql,
                            const std::array<const char*, N>& params,
                            ExecStatusType expectedStatus,
                            const std::string& context) {
    PgResultPtr res(PQexecParams(conn,
                                 sql,
                                 static_cast<int>(N),
                                 nullptr,
                                 params.data(),
                                 nullptr,
                                 nullptr,
                                 0));
    if (!res || PQresultStatus(res.get()) != expectedStatus) {
        throw std::runtime_error(formatPgError(conn, res.get(), context));
    }
    return res;
}

class TransactionGuard {
public:
    explicit TransactionGuard(PGconn* conn)
        : conn_(conn) {
        execCommand(conn_, "BEGIN", "Не удалось начать транзакцию PostgreSQL");
    }

    ~TransactionGuard() {
        if (!committed_ && conn_ != nullptr) {
            PgResultPtr rollbackRes(PQexec(conn_, "ROLLBACK"));
        }
    }

    TransactionGuard(const TransactionGuard&) = delete;
    TransactionGuard& operator=(const TransactionGuard&) = delete;

    void commit() {
        execCommand(conn_, "COMMIT", "Не удалось зафиксировать транзакцию PostgreSQL");
        committed_ = true;
    }

private:
    PGconn* conn_ = nullptr;
    bool committed_ = false;
};

std::uint64_t parseUint64Field(const char* value, const std::string& fieldName) {
    try {
        std::size_t pos = 0;
        const unsigned long long parsed = std::stoull(value, &pos, 10);
        if (pos != std::string(value).size() || parsed == 0) {
            throw std::runtime_error("Некорректное значение поля " + fieldName);
        }
        return static_cast<std::uint64_t>(parsed);
    } catch (const std::exception&) {
        throw std::runtime_error("Не удалось преобразовать поле " + fieldName + " в число");
    }
}

std::uint64_t parseAffectedRows(PGresult* res) {
    const char* tuples = PQcmdTuples(res);
    if (tuples == nullptr || tuples[0] == '\0') {
        return 0;
    }
    try {
        return std::stoull(tuples);
    } catch (const std::exception&) {
        return 0;
    }
}

std::vector<core::Contact> parseContactsFromResult(PGresult* res) {
    std::vector<core::Contact> contacts;
    const int rowCount = PQntuples(res);

    for (int row = 0; row < rowCount; ++row) {
        const std::uint64_t contactId = parseUint64Field(PQgetvalue(res, row, 0), "contacts.id");

        if (contacts.empty() || contacts.back().id != contactId) {
            core::Contact contact;
            contact.id = contactId;
            contact.firstName = PQgetvalue(res, row, 1);
            contact.lastName = PQgetvalue(res, row, 2);
            contact.middleName = PQgetvalue(res, row, 3);
            contact.address = PQgetvalue(res, row, 4);

            if (!PQgetisnull(res, row, 5)) {
                const std::string rawDate = PQgetvalue(res, row, 5);
                if (!rawDate.empty()) {
                    const auto parsedDate = core::Date::fromIsoString(rawDate);
                    if (!parsedDate.has_value()) {
                        throw std::runtime_error("Некорректная дата рождения в БД: " + rawDate);
                    }
                    contact.birthDate = parsedDate;
                }
            }

            contact.email = PQgetvalue(res, row, 6);
            contacts.push_back(std::move(contact));
        }

        if (!PQgetisnull(res, row, 7) && !PQgetisnull(res, row, 8)) {
            const std::string rawType = PQgetvalue(res, row, 7);
            const auto phoneType = core::phoneTypeFromString(rawType);
            if (!phoneType.has_value()) {
                throw std::runtime_error("Неизвестный тип телефона в БД: " + rawType);
            }
            const std::string phoneNumber = PQgetvalue(res, row, 8);
            contacts.back().phones.push_back(core::PhoneNumber{*phoneType, phoneNumber});
        }
    }

    return contacts;
}

void insertPhones(PGconn* conn,
                  std::uint64_t contactId,
                  const std::vector<core::PhoneNumber>& phones) {
    const std::string contactIdStr = std::to_string(contactId);
    for (const auto& phone : phones) {
        const std::string typeStr = core::phoneTypeToString(phone.type);
        const std::array<const char*, 3> params = {
            contactIdStr.c_str(),
            typeStr.c_str(),
            phone.number.c_str()
        };
        execParamsQuery(
            conn,
            "INSERT INTO phone_numbers (contact_id, phone_type, phone_number) "
            "VALUES ($1::bigint, $2, $3)",
            params,
            PGRES_COMMAND_OK,
            "Не удалось сохранить номер телефона в PostgreSQL");
    }
}

}

void PostgresContactRepository::ConnDeleter::operator()(pg_conn* conn) const {
    if (conn != nullptr) {
        PQfinish(conn);
    }
}

PostgresContactRepository::PostgresContactRepository(PostgresConnectionConfig config)
    : config_(std::move(config)) {
    std::lock_guard<std::mutex> lock(mutex_);
    connect();
    ensureSchema();
}

PostgresContactRepository::~PostgresContactRepository() = default;

void PostgresContactRepository::connect() const {
    const std::string portStr = std::to_string(config_.port);

    std::vector<const char*> keys;
    std::vector<const char*> values;

    if (!config_.host.empty()) {
        keys.push_back("host");
        values.push_back(config_.host.c_str());
    }
    keys.push_back("port");
    values.push_back(portStr.c_str());

    if (!config_.dbName.empty()) {
        keys.push_back("dbname");
        values.push_back(config_.dbName.c_str());
    }
    if (!config_.user.empty()) {
        keys.push_back("user");
        values.push_back(config_.user.c_str());
    }
    if (!config_.password.empty()) {
        keys.push_back("password");
        values.push_back(config_.password.c_str());
    }

    keys.push_back("connect_timeout");
    values.push_back("5");
    keys.push_back(nullptr);
    values.push_back(nullptr);

    std::unique_ptr<pg_conn, ConnDeleter> newConn(
        PQconnectdbParams(keys.data(), values.data(), 0));
    if (!newConn || PQstatus(newConn.get()) != CONNECTION_OK) {
        throw std::runtime_error(
            formatPgError(newConn.get(), nullptr, "Ошибка подключения к PostgreSQL"));
    }

    if (PQsetClientEncoding(newConn.get(), "UTF8") != 0) {
        throw std::runtime_error(
            formatPgError(newConn.get(), nullptr, "Не удалось установить кодировку UTF8 в PostgreSQL"));
    }

    conn_ = std::move(newConn);
}

void PostgresContactRepository::ensureConnected() const {
    if (!conn_) {
        connect();
        return;
    }
    if (PQstatus(conn_.get()) != CONNECTION_OK) {
        PQreset(conn_.get());
        if (PQstatus(conn_.get()) == CONNECTION_OK) {
            if (PQsetClientEncoding(conn_.get(), "UTF8") == 0) {
                return;
            }
        }
        connect();
    }
}

void PostgresContactRepository::ensureSchema() {
    ensureConnected();
    TransactionGuard tx(conn_.get());
    execCommand(
        conn_.get(),
        "CREATE TABLE IF NOT EXISTS contacts ("
        "id BIGSERIAL PRIMARY KEY, "
        "first_name VARCHAR(100) NOT NULL, "
        "last_name VARCHAR(100) NOT NULL, "
        "middle_name VARCHAR(100) NOT NULL DEFAULT '', "
        "address TEXT NOT NULL DEFAULT '', "
        "birth_date DATE NULL CHECK (birth_date IS NULL OR birth_date < CURRENT_DATE), "
        "email VARCHAR(255) NOT NULL"
        ")",
        "Ошибка создания таблицы contacts");
    execCommand(
        conn_.get(),
        "CREATE TABLE IF NOT EXISTS phone_numbers ("
        "id BIGSERIAL PRIMARY KEY, "
        "contact_id BIGINT NOT NULL REFERENCES contacts(id) ON DELETE CASCADE, "
        "phone_type VARCHAR(16) NOT NULL CHECK (phone_type IN ('work', 'home', 'service')), "
        "phone_number VARCHAR(32) NOT NULL"
        ")",
        "Ошибка создания таблицы phone_numbers");
    execCommand(
        conn_.get(),
        "CREATE INDEX IF NOT EXISTS idx_contacts_name ON contacts (last_name, first_name, middle_name)",
        "Ошибка создания индекса idx_contacts_name");
    execCommand(
        conn_.get(),
        "CREATE INDEX IF NOT EXISTS idx_contacts_email ON contacts (email)",
        "Ошибка создания индекса idx_contacts_email");
    execCommand(
        conn_.get(),
        "CREATE INDEX IF NOT EXISTS idx_phone_numbers_contact_id ON phone_numbers (contact_id)",
        "Ошибка создания индекса idx_phone_numbers_contact_id");
    execCommand(
        conn_.get(),
        "CREATE INDEX IF NOT EXISTS idx_phone_numbers_number ON phone_numbers (phone_number)",
        "Ошибка создания индекса idx_phone_numbers_number");
    tx.commit();
}

std::vector<core::Contact> PostgresContactRepository::getAll() const {
    std::lock_guard<std::mutex> lock(mutex_);
    ensureConnected();

    PgResultPtr res(PQexec(
        conn_.get(),
        "SELECT c.id, c.first_name, c.last_name, c.middle_name, c.address, "
        "c.birth_date::text, c.email, p.phone_type, p.phone_number "
        "FROM contacts c "
        "LEFT JOIN phone_numbers p ON p.contact_id = c.id "
        "ORDER BY c.id, p.id"));
    if (!res || PQresultStatus(res.get()) != PGRES_TUPLES_OK) {
        throw std::runtime_error(
            formatPgError(conn_.get(), res.get(), "Ошибка загрузки контактов из PostgreSQL"));
    }

    return parseContactsFromResult(res.get());
}

std::optional<core::Contact> PostgresContactRepository::getById(std::uint64_t id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    ensureConnected();

    const std::string idStr = std::to_string(id);
    const std::array<const char*, 1> params = {idStr.c_str()};
    PgResultPtr res = execParamsQuery(
        conn_.get(),
        "SELECT c.id, c.first_name, c.last_name, c.middle_name, c.address, "
        "c.birth_date::text, c.email, p.phone_type, p.phone_number "
        "FROM contacts c "
        "LEFT JOIN phone_numbers p ON p.contact_id = c.id "
        "WHERE c.id = $1::bigint "
        "ORDER BY p.id",
        params,
        PGRES_TUPLES_OK,
        "Ошибка поиска контакта по ID в PostgreSQL");

    std::vector<core::Contact> found = parseContactsFromResult(res.get());
    if (found.empty()) {
        return std::nullopt;
    }
    return found.front();
}

core::Contact PostgresContactRepository::add(const core::Contact& contact) {
    std::lock_guard<std::mutex> lock(mutex_);
    ensureConnected();

    TransactionGuard tx(conn_.get());

    const std::string birthDateStr =
        contact.birthDate.has_value() ? contact.birthDate->toIsoString() : std::string{};
    const std::array<const char*, 6> params = {
        contact.firstName.c_str(),
        contact.lastName.c_str(),
        contact.middleName.c_str(),
        contact.address.c_str(),
        contact.birthDate.has_value() ? birthDateStr.c_str() : nullptr,
        contact.email.c_str()
    };

    PgResultPtr res = execParamsQuery(
        conn_.get(),
        "INSERT INTO contacts (first_name, last_name, middle_name, address, birth_date, email) "
        "VALUES ($1, $2, $3, $4, $5::date, $6) "
        "RETURNING id",
        params,
        PGRES_TUPLES_OK,
        "Ошибка добавления контакта в PostgreSQL");

    if (PQntuples(res.get()) != 1) {
        throw std::runtime_error("PostgreSQL не вернул ID добавленного контакта");
    }

    core::Contact stored = contact;
    stored.id = parseUint64Field(PQgetvalue(res.get(), 0, 0), "contacts.id");

    insertPhones(conn_.get(), stored.id, stored.phones);
    tx.commit();
    return stored;
}

bool PostgresContactRepository::update(const core::Contact& contact) {
    if (contact.id == 0) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    ensureConnected();

    TransactionGuard tx(conn_.get());

    const std::string birthDateStr =
        contact.birthDate.has_value() ? contact.birthDate->toIsoString() : std::string{};
    const std::string idStr = std::to_string(contact.id);
    const std::array<const char*, 7> params = {
        contact.firstName.c_str(),
        contact.lastName.c_str(),
        contact.middleName.c_str(),
        contact.address.c_str(),
        contact.birthDate.has_value() ? birthDateStr.c_str() : nullptr,
        contact.email.c_str(),
        idStr.c_str()
    };

    PgResultPtr updateRes = execParamsQuery(
        conn_.get(),
        "UPDATE contacts "
        "SET first_name = $1, last_name = $2, middle_name = $3, address = $4, "
        "birth_date = $5::date, email = $6 "
        "WHERE id = $7::bigint",
        params,
        PGRES_COMMAND_OK,
        "Ошибка обновления контакта в PostgreSQL");

    if (parseAffectedRows(updateRes.get()) == 0) {
        return false;
    }

    const std::array<const char*, 1> idParams = {idStr.c_str()};
    execParamsQuery(
        conn_.get(),
        "DELETE FROM phone_numbers WHERE contact_id = $1::bigint",
        idParams,
        PGRES_COMMAND_OK,
        "Ошибка обновления телефонов контакта в PostgreSQL");

    insertPhones(conn_.get(), contact.id, contact.phones);
    tx.commit();
    return true;
}

bool PostgresContactRepository::remove(std::uint64_t id) {
    if (id == 0) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    ensureConnected();

    const std::string idStr = std::to_string(id);
    const std::array<const char*, 1> params = {idStr.c_str()};
    PgResultPtr res = execParamsQuery(
        conn_.get(),
        "DELETE FROM contacts WHERE id = $1::bigint",
        params,
        PGRES_COMMAND_OK,
        "Ошибка удаления контакта из PostgreSQL");

    return parseAffectedRows(res.get()) > 0;
}

}
