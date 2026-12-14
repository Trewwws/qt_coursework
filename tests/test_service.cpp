#include "TestFramework.hpp"

#include "core/IContactRepository.hpp"
#include "core/PhoneBookService.hpp"

#include <algorithm>
#include <memory>
#include <vector>

namespace {

using namespace phonebook::core;

class InMemoryContactRepository final : public IContactRepository {
public:
    std::vector<Contact> getAll() const override {
        return contacts_;
    }

    std::optional<Contact> getById(std::uint64_t id) const override {
        const auto it = std::find_if(contacts_.begin(), contacts_.end(), [id](const Contact& c) {
            return c.id == id;
        });
        if (it == contacts_.end()) {
            return std::nullopt;
        }
        return *it;
    }

    Contact add(const Contact& contact) override {
        Contact copy = contact;
        copy.id = nextId_++;
        contacts_.push_back(copy);
        return copy;
    }

    bool update(const Contact& contact) override {
        const auto it = std::find_if(contacts_.begin(), contacts_.end(), [&contact](const Contact& c) {
            return c.id == contact.id;
        });
        if (it == contacts_.end()) {
            return false;
        }
        *it = contact;
        return true;
    }

    bool remove(std::uint64_t id) override {
        const auto it = std::find_if(contacts_.begin(), contacts_.end(), [id](const Contact& c) {
            return c.id == id;
        });
        if (it == contacts_.end()) {
            return false;
        }
        contacts_.erase(it);
        return true;
    }

private:
    std::vector<Contact> contacts_;
    std::uint64_t nextId_ = 1;
};

Contact makeSample(std::string lastName,
                   std::string firstName,
                   std::string middleName,
                   std::string address,
                   std::optional<Date> birthDate,
                   std::string email,
                   std::vector<PhoneNumber> phones) {
    Contact c;
    c.lastName = std::move(lastName);
    c.firstName = std::move(firstName);
    c.middleName = std::move(middleName);
    c.address = std::move(address);
    c.birthDate = birthDate;
    c.email = std::move(email);
    c.phones = std::move(phones);
    return c;
}

}

TEST_CASE("PhoneBookService: CRUD, normalization, and validation") {
    PhoneBookService service(std::make_unique<InMemoryContactRepository>());

    Contact invalid = makeSample("", "Иван", "", "", std::nullopt, "bad", {});
    const auto badAdd = service.addContact(invalid);
    CHECK(!badAdd.isValid);
    CHECK(service.getAllContacts().empty());

    std::uint64_t id1 = 0;
    std::uint64_t id2 = 0;
    const auto ok1 = service.addContact(
        makeSample("  Иванов  ", "  Иван  ", "  Иванович ", "  ул.   Мира, д. 1 ",
                   Date{15, 3, 1995}, "  ivan1 @ mail.ru ",
                   {{PhoneType::Work, "+7(812)123-45-67"}, {PhoneType::Home, "88127654321"}}),
        &id1);
    REQUIRE(ok1.isValid);
    CHECK_EQ(id1, static_cast<std::uint64_t>(1));

    const auto ok2 = service.addContact(
        makeSample("Иванова", "Мария", "", "", std::nullopt, "ivan1@mail.ru",
                   {{PhoneType::Service, "+78120000001"}}),
        &id2);
    REQUIRE(ok2.isValid);
    CHECK_EQ(id2, static_cast<std::uint64_t>(2));

    const auto loaded1 = service.getContactById(id1);
    REQUIRE(loaded1.has_value());
    CHECK_EQ(loaded1->email, std::string("ivan1@mail.ru"));
    CHECK_EQ(loaded1->address, std::string("ул. Мира, д. 1"));

    Contact updated = *loaded1;
    updated.firstName = "Петр";
    const auto okUpd = service.updateContact(updated);
    CHECK(okUpd.isValid);
    CHECK_EQ(service.getContactById(id1)->firstName, std::string("Петр"));

    Contact missing = updated;
    missing.id = 999;
    const auto missingUpd = service.updateContact(missing);
    CHECK(!missingUpd.isValid);
    CHECK(missingUpd.fieldErrors.count("id") == 1);

    CHECK(service.deleteContact(id2));
    CHECK(!service.deleteContact(id2));
    CHECK_EQ(service.getAllContacts().size(), static_cast<std::size_t>(1));
}

TEST_CASE("PhoneBookService: general and multi-field search (case-insensitive UTF-8)") {
    PhoneBookService service(std::make_unique<InMemoryContactRepository>());

    service.addContact(makeSample("Ёлкин", "Андрей", "Сергеевич", "г. Санкт-Петербург, Невский пр., 10",
                                  Date{10, 5, 1990}, "elkin@mail.ru",
                                  {{PhoneType::Work, "+7(812)111-22-33"},
                                   {PhoneType::Home, "88129998877"}}));
    service.addContact(makeSample("Петров", "Иван", "Петрович", "г. Москва, ул. Тверская, 5",
                                  Date{20, 11, 1985}, "petrov@example.com",
                                  {{PhoneType::Service, "+7(495)555-00-01"}}));
    service.addContact(makeSample("Сидоров", "Алексей", "", "г. Санкт-Петербург, ул. Мира, 3",
                                  Date{10, 5, 1990}, "sidorov@mail.ru",
                                  {{PhoneType::Home, "+7(812)111-00-00"}}));

    ContactSearchCriteria c1;
    c1.generalQuery = "ёЛкИн";
    const auto r1 = service.searchContacts(c1);
    REQUIRE_EQ(r1.size(), static_cast<std::size_t>(1));
    CHECK_EQ(r1[0].lastName, std::string("Ёлкин"));

    ContactSearchCriteria c2;
    c2.generalQuery = "санкт-петербург";
    CHECK_EQ(service.searchContacts(c2).size(), static_cast<std::size_t>(2));

    ContactSearchCriteria c3;
    c3.address = "санкт-петербург";
    c3.email = "mail.ru";
    c3.birthDate = Date{10, 5, 1990};
    c3.phone = "111";
    c3.phoneType = PhoneType::Home;
    const auto r3 = service.searchContacts(c3);
    REQUIRE_EQ(r3.size(), static_cast<std::size_t>(1));
    CHECK_EQ(r3[0].lastName, std::string("Сидоров"));
}

TEST_CASE("PhoneBookService: sorting by all fields, Russian Yo collation, and NULLS LAST") {
    PhoneBookService service(std::make_unique<InMemoryContactRepository>());

    service.addContact(makeSample("Жуков", "Борис", "", "", std::nullopt, "z@mail.ru",
                                  {{PhoneType::Work, "89000000003"}}));
    service.addContact(makeSample("Ёлкин", "Антон", "Викторович", "ул. Б, 2", Date{1, 1, 1990}, "b@mail.ru",
                                  {{PhoneType::Work, "89000000001"}}));
    service.addContact(makeSample("Абрикосов", "Яков", "Александрович", "ул. А, 1", Date{1, 1, 1980}, "a@mail.ru",
                                  {{PhoneType::Work, "89000000002"}}));
    service.addContact(makeSample("Елкин", "Дмитрий", "", "", Date{1, 1, 2000}, "c@mail.ru",
                                  {{PhoneType::Work, "89000000004"}}));

    const auto all = service.getAllContacts();

    const auto byLastAsc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::LastName, SortOrder::Ascending});
    REQUIRE_EQ(byLastAsc.size(), static_cast<std::size_t>(4));
    CHECK_EQ(byLastAsc[0].lastName, std::string("Абрикосов"));
    CHECK_EQ(byLastAsc[1].lastName, std::string("Елкин"));
    CHECK_EQ(byLastAsc[2].lastName, std::string("Ёлкин"));
    CHECK_EQ(byLastAsc[3].lastName, std::string("Жуков"));

    const auto byLastDesc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::LastName, SortOrder::Descending});
    CHECK_EQ(byLastDesc[0].lastName, std::string("Жуков"));
    CHECK_EQ(byLastDesc[3].lastName, std::string("Абрикосов"));

    const auto byFirstAsc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::FirstName, SortOrder::Ascending});
    CHECK_EQ(byFirstAsc[0].firstName, std::string("Антон"));
    CHECK_EQ(byFirstAsc[3].firstName, std::string("Яков"));

    const auto byMidAsc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::MiddleName, SortOrder::Ascending});
    CHECK_EQ(byMidAsc[0].middleName, std::string("Александрович"));
    CHECK_EQ(byMidAsc[1].middleName, std::string("Викторович"));
    CHECK(byMidAsc[2].middleName.empty());
    CHECK(byMidAsc[3].middleName.empty());

    const auto byMidDesc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::MiddleName, SortOrder::Descending});
    CHECK_EQ(byMidDesc[0].middleName, std::string("Викторович"));
    CHECK_EQ(byMidDesc[1].middleName, std::string("Александрович"));
    CHECK(byMidDesc[2].middleName.empty());
    CHECK(byMidDesc[3].middleName.empty());

    const auto byAddrDesc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::Address, SortOrder::Descending});
    CHECK_EQ(byAddrDesc[0].address, std::string("ул. Б, 2"));
    CHECK_EQ(byAddrDesc[1].address, std::string("ул. А, 1"));
    CHECK(byAddrDesc[2].address.empty());

    const auto byDobAsc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::BirthDate, SortOrder::Ascending});
    CHECK(byDobAsc[0].birthDate == Date{1, 1, 1980});
    CHECK(byDobAsc[1].birthDate == Date{1, 1, 1990});
    CHECK(byDobAsc[2].birthDate == Date{1, 1, 2000});
    CHECK(!byDobAsc[3].birthDate.has_value());

    const auto byDobDesc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::BirthDate, SortOrder::Descending});
    CHECK(byDobDesc[0].birthDate == Date{1, 1, 2000});
    CHECK(!byDobDesc[3].birthDate.has_value());

    const auto byEmailAsc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::Email, SortOrder::Ascending});
    CHECK_EQ(byEmailAsc[0].email, std::string("a@mail.ru"));
    CHECK_EQ(byEmailAsc[3].email, std::string("z@mail.ru"));

    const auto byPhoneAsc = PhoneBookService::sortContacts(
        all, SortCriteria{ContactSortField::PrimaryPhone, SortOrder::Ascending});
    CHECK_EQ(byPhoneAsc[0].phones.front().number, std::string("89000000001"));
    CHECK_EQ(byPhoneAsc[3].phones.front().number, std::string("89000000004"));
}
