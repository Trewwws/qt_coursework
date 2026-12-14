#include "TestFramework.hpp"

#include "core/IContactRepository.hpp"
#include "core/PhoneBookService.hpp"
#include "gui/ContactDialog.hpp"
#include "gui/ContactFilterProxyModel.hpp"
#include "gui/ContactTableModel.hpp"
#include "gui/MainWindow.hpp"

#include <QApplication>
#include <QDate>
#include <QtGlobal>

#include <algorithm>
#include <memory>
#include <vector>

namespace {

using namespace phonebook::core;
using namespace phonebook::gui;

QApplication& ensureQApplication() {
    if (QApplication::instance() == nullptr) {
        if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
            qputenv("QT_QPA_PLATFORM", "offscreen");
        }
        static int argc = 1;
        static char arg0[] = "phonebook_tests";
        static char* argv[] = {arg0, nullptr};
        static QApplication app(argc, argv);
    }
    return *static_cast<QApplication*>(QApplication::instance());
}

class MemoryRepo final : public IContactRepository {
public:
    std::vector<Contact> getAll() const override {
        return items_;
    }

    std::optional<Contact> getById(std::uint64_t id) const override {
        for (const auto& item : items_) {
            if (item.id == id) {
                return item;
            }
        }
        return std::nullopt;
    }

    Contact add(const Contact& contact) override {
        Contact copy = contact;
        copy.id = nextId_++;
        items_.push_back(copy);
        return copy;
    }

    bool update(const Contact& contact) override {
        for (auto& item : items_) {
            if (item.id == contact.id) {
                item = contact;
                return true;
            }
        }
        return false;
    }

    bool remove(std::uint64_t id) override {
        const auto it = std::find_if(items_.begin(), items_.end(), [id](const Contact& c) {
            return c.id == id;
        });
        if (it == items_.end()) {
            return false;
        }
        items_.erase(it);
        return true;
    }

private:
    std::vector<Contact> items_;
    std::uint64_t nextId_ = 1;
};

Contact makeContact(std::uint64_t id,
                    std::string lastName,
                    std::string firstName,
                    std::string middleName,
                    std::optional<Date> birthDate,
                    std::string email,
                    std::string address,
                    std::vector<PhoneNumber> phones) {
    Contact c;
    c.id = id;
    c.lastName = std::move(lastName);
    c.firstName = std::move(firstName);
    c.middleName = std::move(middleName);
    c.birthDate = birthDate;
    c.email = std::move(email);
    c.address = std::move(address);
    c.phones = std::move(phones);
    return c;
}

}

TEST_CASE("ContactTableModel: columns, roles, QDate sort role, and lookup") {
    ensureQApplication();

    ContactTableModel model;
    model.setContacts({
        makeContact(10, "Иванов", "Иван", "Иванович", Date{5, 3, 1991},
                    "ivanov@mail.ru", "ул. Мира, 1",
                    {{PhoneType::Work, "+7(812)111-22-33"}, {PhoneType::Home, "88120000001"}}),
        makeContact(20, "Петров", "Пётр", "", std::nullopt,
                    "petrov@mail.ru", "",
                    {{PhoneType::Service, "+78129998877"}})
    });

    CHECK_EQ(model.rowCount(), 2);
    CHECK_EQ(model.columnCount(), static_cast<int>(ContactTableModel::ColumnCount));
    CHECK_EQ(model.findRowById(20), 1);
    CHECK_EQ(model.findRowById(999), -1);

    CHECK(model.headerData(ContactTableModel::LastNameColumn, Qt::Horizontal).toString() == "Фамилия");
    CHECK(model.data(model.index(0, ContactTableModel::BirthDateColumn), Qt::DisplayRole).toString() ==
          "05.03.1991");
    CHECK(model.data(model.index(0, ContactTableModel::BirthDateColumn), ContactTableModel::SortRole).toDate() ==
          QDate(1991, 3, 5));
    CHECK(!model.data(model.index(1, ContactTableModel::BirthDateColumn), ContactTableModel::SortRole).toDate().isValid());
    CHECK_EQ(model.data(model.index(0, ContactTableModel::LastNameColumn), ContactTableModel::ContactIdRole).toULongLong(),
             static_cast<qulonglong>(10));
}

TEST_CASE("ContactFilterProxyModel: multi-field filtering and NULLS LAST QDate sorting") {
    ensureQApplication();

    ContactTableModel source;
    source.setContacts({
        makeContact(1, "Жуков", "Борис", "", std::nullopt, "z@mail.ru", "",
                    {{PhoneType::Work, "89000000003"}}),
        makeContact(2, "Ёлкин", "Антон", "Викторович", Date{10, 5, 1990}, "b@mail.ru", "ул. Б, 2",
                    {{PhoneType::Home, "+7(812)111-22-33"}}),
        makeContact(3, "Абрикосов", "Яков", "Александрович", Date{1, 1, 1980}, "a@mail.ru", "ул. А, 1",
                    {{PhoneType::Work, "89000000002"}}),
        makeContact(4, "Елкин", "Дмитрий", "", Date{20, 12, 2000}, "c@mail.ru", "",
                    {{PhoneType::Service, "89000000004"}})
    });

    ContactFilterProxyModel proxy;
    proxy.setSourceModel(&source);

    proxy.sort(ContactTableModel::LastNameColumn, Qt::AscendingOrder);
    REQUIRE_EQ(proxy.rowCount(), 4);
    CHECK(proxy.index(0, ContactTableModel::LastNameColumn).data().toString() == "Абрикосов");
    CHECK(proxy.index(1, ContactTableModel::LastNameColumn).data().toString() == "Елкин");
    CHECK(proxy.index(2, ContactTableModel::LastNameColumn).data().toString() == "Ёлкин");
    CHECK(proxy.index(3, ContactTableModel::LastNameColumn).data().toString() == "Жуков");

    proxy.sort(ContactTableModel::BirthDateColumn, Qt::AscendingOrder);
    CHECK(proxy.index(0, ContactTableModel::LastNameColumn).data().toString() == "Абрикосов");
    CHECK(proxy.index(1, ContactTableModel::LastNameColumn).data().toString() == "Ёлкин");
    CHECK(proxy.index(2, ContactTableModel::LastNameColumn).data().toString() == "Елкин");
    CHECK(proxy.index(3, ContactTableModel::LastNameColumn).data().toString() == "Жуков");

    proxy.sort(ContactTableModel::BirthDateColumn, Qt::DescendingOrder);
    CHECK(proxy.index(0, ContactTableModel::LastNameColumn).data().toString() == "Елкин");
    CHECK(proxy.index(1, ContactTableModel::LastNameColumn).data().toString() == "Ёлкин");
    CHECK(proxy.index(2, ContactTableModel::LastNameColumn).data().toString() == "Абрикосов");
    CHECK(proxy.index(3, ContactTableModel::LastNameColumn).data().toString() == "Жуков");

    proxy.sort(ContactTableModel::MiddleNameColumn, Qt::DescendingOrder);
    CHECK(proxy.index(0, ContactTableModel::LastNameColumn).data().toString() == "Ёлкин");
    CHECK(proxy.index(1, ContactTableModel::LastNameColumn).data().toString() == "Абрикосов");
    CHECK(proxy.index(2, ContactTableModel::MiddleNameColumn).data().toString().isEmpty());
    CHECK(proxy.index(3, ContactTableModel::MiddleNameColumn).data().toString().isEmpty());

    ContactSearchCriteria criteria;
    criteria.generalQuery = "ёлкин";
    criteria.phoneType = PhoneType::Home;
    criteria.birthDate = Date{10, 5, 1990};
    proxy.setSearchCriteria(criteria);
    REQUIRE_EQ(proxy.rowCount(), 1);
    CHECK(proxy.index(0, ContactTableModel::LastNameColumn).data().toString() == "Ёлкин");
}

TEST_CASE("ContactDialog: validation, normalization, and optional birthDate") {
    ensureQApplication();

    ContactDialog invalidDialog;
    CHECK(!invalidDialog.tryAccept());

    Contact initial = makeContact(
        7,
        "  Иванов ",
        " Иван ",
        "",
        Date{12, 6, 1995},
        " ivan @ mail.ru ",
        " ул.  Мира, 5 ",
        {{PhoneType::Work, "+7(812)123-45-67"}});

    ContactDialog editDialog;
    editDialog.setContact(initial);
    REQUIRE(editDialog.tryAccept());

    const Contact saved = editDialog.getContact();
    CHECK_EQ(saved.id, static_cast<std::uint64_t>(7));
    CHECK_EQ(saved.lastName, std::string("Иванов"));
    CHECK_EQ(saved.firstName, std::string("Иван"));
    CHECK_EQ(saved.email, std::string("ivan@mail.ru"));
    CHECK_EQ(saved.address, std::string("ул. Мира, 5"));
    CHECK(saved.birthDate == Date{12, 6, 1995});

    Contact withoutDate = initial;
    withoutDate.birthDate = std::nullopt;
    editDialog.setContact(withoutDate);
    REQUIRE(editDialog.tryAccept());
    CHECK(!editDialog.getContact().birthDate.has_value());

    Contact badPhone = initial;
    badPhone.phones = {{PhoneType::Home, "123"}};
    editDialog.setContact(badPhone);
    CHECK(!editDialog.tryAccept());
}

TEST_CASE("MainWindow: smoke test loading contacts from service") {
    QApplication& app = ensureQApplication();

    auto repo = std::make_unique<MemoryRepo>();
    PhoneBookService service(std::move(repo));
    service.addContact(makeContact(
        0,
        "Сидоров",
        "Алексей",
        "",
        Date{1, 2, 1988},
        "sidorov@mail.ru",
        "",
        {{PhoneType::Work, "88121234567"}}));

    MainWindow window(service, "Файл: test.json");
    window.show();
    app.processEvents();
    window.refreshTable();
    app.processEvents();
    CHECK(window.windowTitle() == "Телефонный справочник");
    window.close();
}
