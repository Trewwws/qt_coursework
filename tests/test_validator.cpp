#include "TestFramework.hpp"

#include "core/ContactValidator.hpp"

using phonebook::core::Contact;
using phonebook::core::ContactValidator;
using phonebook::core::Date;
using phonebook::core::PhoneNumber;
using phonebook::core::PhoneType;

TEST_CASE("ContactValidator: space and email normalization") {
    CHECK_EQ(ContactValidator::normalizeSpaces("   Иван   Иванович   "),
             std::string("Иван Иванович"));
    CHECK_EQ(ContactValidator::normalizeSpaces("\t  Анна-Мария \n "),
             std::string("Анна-Мария"));
    CHECK_EQ(ContactValidator::normalizeSpaces("   "), std::string(""));

    CHECK_EQ(ContactValidator::normalizeEmail("  user @ domain.com  "),
             std::string("user@domain.com"));
    CHECK_EQ(ContactValidator::normalizeEmail("user@domain.com"),
             std::string("user@domain.com"));
    CHECK_EQ(ContactValidator::normalizeEmail("  us er @ domain.com "),
             std::string("us er@domain.com"));
}

TEST_CASE("ContactValidator: name parts (Russian, Latin, digits, hyphens)") {
    CHECK(ContactValidator::validateNamePart("Иван", true));
    CHECK(ContactValidator::validateNamePart("Ёлкин", true));
    CHECK(ContactValidator::validateNamePart("Анна-Мария", true));
    CHECK(ContactValidator::validateNamePart("  Jean   Luc 2 ", true));
    CHECK(ContactValidator::validateNamePart("Я", true));
    CHECK(ContactValidator::validateNamePart("Де-Фер 3", true));

    CHECK(ContactValidator::validateNamePart("", false));
    CHECK(ContactValidator::validateNamePart("   ", false));
    CHECK(!ContactValidator::validateNamePart("", true));
    CHECK(!ContactValidator::validateNamePart("   ", true));

    CHECK(!ContactValidator::validateNamePart("2Иван", true));
    CHECK(!ContactValidator::validateNamePart("-Иван", true));
    CHECK(!ContactValidator::validateNamePart("Иван-", true));
    CHECK(!ContactValidator::validateNamePart("Иван_", true));
    CHECK(!ContactValidator::validateNamePart("Иван@mail", true));
    CHECK(!ContactValidator::validateNamePart("2-", false));
}

TEST_CASE("ContactValidator: all 6 phone formats and invalid cases") {
    CHECK(ContactValidator::validatePhone("+78121234567"));
    CHECK(ContactValidator::validatePhone("88121234567"));
    CHECK(ContactValidator::validatePhone("+7(812)1234567"));
    CHECK(ContactValidator::validatePhone("8(812)1234567"));
    CHECK(ContactValidator::validatePhone("+7(812)123-45-67"));
    CHECK(ContactValidator::validatePhone("  8(812)123-45-67  "));

    CHECK(!ContactValidator::validatePhone(""));
    CHECK(!ContactValidator::validatePhone("78121234567"));
    CHECK(!ContactValidator::validatePhone("+7 812 1234567"));
    CHECK(!ContactValidator::validatePhone("+7(812)123-4567"));
    CHECK(!ContactValidator::validatePhone("8(81)123-45-67"));
    CHECK(!ContactValidator::validatePhone("+7(812)12345678"));
    CHECK(!ContactValidator::validatePhone("+7(812)123456"));
    CHECK(!ContactValidator::validatePhone("+7812-123-45-67"));
    CHECK(!ContactValidator::validatePhone("+1(812)123-45-67"));
}

TEST_CASE("ContactValidator: email validation strictly per specification") {
    CHECK(ContactValidator::validateEmail("user@example"));
    CHECK(ContactValidator::validateEmail("ivan123@mail.ru"));
    CHECK(ContactValidator::validateEmail("  User1 @ sub.domain2.com  "));

    CHECK(!ContactValidator::validateEmail(""));
    CHECK(!ContactValidator::validateEmail("user"));
    CHECK(!ContactValidator::validateEmail("@domain.ru"));
    CHECK(!ContactValidator::validateEmail("user@"));
    CHECK(!ContactValidator::validateEmail("user@.ru"));
    CHECK(!ContactValidator::validateEmail("user@domain."));
    CHECK(!ContactValidator::validateEmail("user@domain..ru"));
    CHECK(!ContactValidator::validateEmail("us er@domain.ru"));
    CHECK(!ContactValidator::validateEmail("user.name@domain.ru"));
    CHECK(!ContactValidator::validateEmail("иван@mail.ru"));
    CHECK(!ContactValidator::validateEmail("a@b@c.ru"));
}

TEST_CASE("ContactValidator: birthDate and address validation") {
    CHECK(ContactValidator::validateBirthDate("15.03.1995"));
    CHECK(ContactValidator::validateBirthDate("29.02.2000"));
    CHECK(ContactValidator::validateBirthDate("", false));
    CHECK(!ContactValidator::validateBirthDate("", true));
    CHECK(!ContactValidator::validateBirthDate("29.02.2023"));
    CHECK(!ContactValidator::validateBirthDate("31.04.2000"));
    CHECK(!ContactValidator::validateBirthDate(Date::today().toString()));

    CHECK(ContactValidator::validateAddress(""));
    CHECK(ContactValidator::validateAddress("   "));
    CHECK(ContactValidator::validateAddress(
        "г. Санкт-Петербург, ул. Политехническая, д. 29/1 (корп. 2), кв. № 15 #3"));
    CHECK(!ContactValidator::validateAddress("ул. Ленина\nд. 5"));
    CHECK(!ContactValidator::validateAddress("ул. Ленина\tд. 5"));
    CHECK(!ContactValidator::validateAddress("ул. Ленина <script>"));
}

TEST_CASE("ContactValidator: full contact validation and fieldErrors") {
    ContactValidator validator;

    Contact valid;
    valid.firstName = "  Иван  ";
    valid.lastName = "  Иванов  ";
    valid.middleName = "   Иванович  ";
    valid.email = "  ivan1 @ mail.ru ";
    valid.birthDate = Date{15, 3, 1995};
    valid.address = "  г. Москва,   ул. Мира, д. 1 ";
    valid.phones = {PhoneNumber{PhoneType::Work, " +7(812)123-45-67 "}};

    const auto okRes = validator.validateContact(valid);
    CHECK(okRes.isValid);
    CHECK(okRes.fieldErrors.empty());

    const Contact normalized = ContactValidator::normalizeContact(valid);
    CHECK_EQ(normalized.firstName, std::string("Иван"));
    CHECK_EQ(normalized.email, std::string("ivan1@mail.ru"));
    CHECK_EQ(normalized.address, std::string("г. Москва, ул. Мира, д. 1"));

    Contact invalid;
    invalid.firstName = "123";
    invalid.lastName = "Петров-";
    invalid.middleName = "-Иванович";
    invalid.email = "bad email";
    invalid.birthDate = Date::today();
    invalid.address = "bad\naddress";

    const auto badRes = validator.validateContact(invalid);
    CHECK(!badRes.isValid);
    CHECK(badRes.fieldErrors.count("firstName") == 1);
    CHECK(badRes.fieldErrors.count("lastName") == 1);
    CHECK(badRes.fieldErrors.count("middleName") == 1);
    CHECK(badRes.fieldErrors.count("email") == 1);
    CHECK(badRes.fieldErrors.count("birthDate") == 1);
    CHECK(badRes.fieldErrors.count("address") == 1);
    CHECK(badRes.fieldErrors.count("phones") == 1);

    invalid.phones = {
        PhoneNumber{PhoneType::Work, "+78121234567"},
        PhoneNumber{PhoneType::Home, "invalid"}
    };
    const auto badPhoneRes = validator.validateContact(invalid);
    CHECK(!badPhoneRes.isValid);
    CHECK(badPhoneRes.fieldErrors.count("phones[1]") == 1);
    CHECK(badPhoneRes.fieldErrors.count("phones[0]") == 0);
}
