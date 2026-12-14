#include "cli/CliApp.hpp"

#include "core/ContactValidator.hpp"
#include "core/TextUtils.hpp"

#include <algorithm>
#include <limits>
#include <utility>

namespace phonebook::cli {

namespace {

bool isCancelInput(const std::string& raw) {
    const std::string lower = core::text::toLowerUtf8(core::text::trim(raw));
    return lower == "!отмена" || lower == "!cancel";
}

bool isYesInput(const std::string& raw) {
    const std::string lower = core::text::toLowerUtf8(core::text::trim(raw));
    return lower == "д" || lower == "да" || lower == "y" || lower == "yes";
}

std::optional<std::uint64_t> parsePositiveUint64(const std::string& raw) {
    const std::string trimmed = core::text::trim(raw);
    if (trimmed.empty()) {
        return std::nullopt;
    }
    for (unsigned char ch : trimmed) {
        if (ch < '0' || ch > '9') {
            return std::nullopt;
        }
    }
    try {
        std::size_t pos = 0;
        const unsigned long long value = std::stoull(trimmed, &pos, 10);
        if (pos != trimmed.size() || value == 0) {
            return std::nullopt;
        }
        return static_cast<std::uint64_t>(value);
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<int> parseMenuChoice(const std::string& raw) {
    const std::string trimmed = core::text::trim(raw);
    if (trimmed.empty()) {
        return std::nullopt;
    }
    for (std::size_t i = 0; i < trimmed.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(trimmed[i]);
        if (ch < '0' || ch > '9') {
            return std::nullopt;
        }
    }
    try {
        std::size_t pos = 0;
        const int value = std::stoi(trimmed, &pos, 10);
        if (pos != trimmed.size()) {
            return std::nullopt;
        }
        return value;
    } catch (...) {
        return std::nullopt;
    }
}

}

CliApp::CliApp(core::PhoneBookService& service,
               std::istream& in,
               std::ostream& out,
               std::string storageDescription)
    : service_(service),
      in_(in),
      out_(out),
      storageDescription_(std::move(storageDescription)) {}

int CliApp::run() {
    while (true) {
        printMainMenu();
        std::string line;
        if (!readLine("Выберите действие: ", line)) {
            out_ << "\nЗавершение работы.\n";
            return 0;
        }

        const auto choice = parseMenuChoice(line);
        if (!choice.has_value()) {
            out_ << "Ошибка: введите номер пункта меню.\n\n";
            continue;
        }

        switch (*choice) {
        case 1:
            handleListAll();
            break;
        case 2:
            handleSearch();
            break;
        case 3:
            handleSort();
            break;
        case 4:
            handleAdd();
            break;
        case 5:
            handleEdit();
            break;
        case 6:
            handleDelete();
            break;
        case 0:
            out_ << "Выход из программы.\n";
            return 0;
        default:
            out_ << "Неизвестный пункт меню. Выберите от 0 до 6.\n\n";
            break;
        }
    }
}

void CliApp::printMainMenu() const {
    out_ << "\n=== Телефонный справочник ===\n";
    if (!storageDescription_.empty()) {
        out_ << "[Хранилище: " << storageDescription_ << "]\n";
    }
    out_ << "1. Показать все контакты\n"
         << "2. Поиск контактов\n"
         << "3. Сортировка контактов\n"
         << "4. Добавить контакт\n"
         << "5. Редактировать контакт\n"
         << "6. Удалить контакт\n"
         << "0. Выход\n";
}

void CliApp::handleListAll() {
    const auto contacts = service_.getAllContacts();
    out_ << "\n--- Все контакты (" << contacts.size() << ") ---\n";
    printContacts(contacts);
}

void CliApp::handleSearch() {
    out_ << "\n--- Поиск контактов ---\n"
         << "1. Быстрый поиск по всем полям\n"
         << "2. Расширенный поиск (по нескольким полям)\n"
         << "0. Назад\n";

    std::string choiceLine;
    if (!readLine("Выберите режим поиска: ", choiceLine)) {
        return;
    }

    const auto mode = parseMenuChoice(choiceLine);
    if (!mode.has_value() || *mode == 0) {
        return;
    }

    core::ContactSearchCriteria criteria;
    if (*mode == 1) {
        if (!readLine("Введите строку для поиска: ", criteria.generalQuery)) {
            return;
        }
    } else if (*mode == 2) {
        out_ << "(Нажмите Enter, чтобы пропустить критерий)\n";
        if (!readLine("Фамилия: ", criteria.lastName) ||
            !readLine("Имя: ", criteria.firstName) ||
            !readLine("Отчество: ", criteria.middleName) ||
            !readLine("Адрес: ", criteria.address) ||
            !readLine("E-mail: ", criteria.email) ||
            !readLine("Номер телефона (подстрока): ", criteria.phone)) {
            return;
        }
        criteria.phoneType = promptPhoneType(true);

        while (true) {
            std::string dateLine;
            if (!readLine("Дата рождения (ДД.ММ.ГГГГ, Enter - пропустить): ", dateLine)) {
                return;
            }
            const std::string trimmedDate = core::text::trim(dateLine);
            if (trimmedDate.empty()) {
                break;
            }
            const auto parsed = core::Date::fromString(trimmedDate);
            if (!parsed.has_value()) {
                out_ << "Некорректная дата. Используйте формат ДД.ММ.ГГГГ.\n";
                continue;
            }
            criteria.birthDate = *parsed;
            break;
        }
    } else {
        out_ << "Неверный выбор режима поиска.\n";
        return;
    }

    const auto results = service_.searchContacts(criteria);
    out_ << "\n--- Результаты поиска (" << results.size() << ") ---\n";
    printContacts(results);
}

void CliApp::handleSort() {
    out_ << "\n--- Сортировка контактов ---\n"
         << "Поле сортировки:\n"
         << "1. Фамилия\n"
         << "2. Имя\n"
         << "3. Отчество\n"
         << "4. Адрес\n"
         << "5. Дата рождения\n"
         << "6. E-mail\n"
         << "7. Основной телефон\n"
         << "0. Назад\n";

    std::string fieldLine;
    if (!readLine("Выберите поле: ", fieldLine)) {
        return;
    }
    const auto fieldChoice = parseMenuChoice(fieldLine);
    if (!fieldChoice.has_value() || *fieldChoice == 0) {
        return;
    }

    core::SortCriteria criteria;
    switch (*fieldChoice) {
    case 1: criteria.field = core::ContactSortField::LastName; break;
    case 2: criteria.field = core::ContactSortField::FirstName; break;
    case 3: criteria.field = core::ContactSortField::MiddleName; break;
    case 4: criteria.field = core::ContactSortField::Address; break;
    case 5: criteria.field = core::ContactSortField::BirthDate; break;
    case 6: criteria.field = core::ContactSortField::Email; break;
    case 7: criteria.field = core::ContactSortField::PrimaryPhone; break;
    default:
        out_ << "Некорректный выбор поля.\n";
        return;
    }

    out_ << "Порядок:\n"
         << "1. По возрастанию\n"
         << "2. По убыванию\n";
    std::string orderLine;
    if (!readLine("Выберите порядок (по умолчанию 1): ", orderLine)) {
        return;
    }
    const std::string trimmedOrder = core::text::trim(orderLine);
    if (!trimmedOrder.empty()) {
        const auto orderChoice = parseMenuChoice(trimmedOrder);
        if (!orderChoice.has_value() || (*orderChoice != 1 && *orderChoice != 2)) {
            out_ << "Некорректный порядок сортировки.\n";
            return;
        }
        criteria.order = (*orderChoice == 2) ? core::SortOrder::Descending : core::SortOrder::Ascending;
    }

    const auto sorted = core::PhoneBookService::sortContacts(service_.getAllContacts(), criteria);
    out_ << "\n--- Отсортированные контакты (" << sorted.size() << ") ---\n";
    printContacts(sorted);
}

void CliApp::handleAdd() {
    out_ << "\n--- Добавление контакта (введите '!отмена' для возврата в меню) ---\n";
    core::Contact contact;

    if (!promptTextField(
            "Фамилия* (буквы, цифры, пробел, дефис; начало с буквы): ",
            [](const std::string& val) { return core::ContactValidator::validateNamePart(val, true); },
            "Некорректная фамилия. Должна начинаться с буквы и не заканчиваться дефисом.",
            contact.lastName)) {
        out_ << "Добавление отменено.\n";
        return;
    }

    if (!promptTextField(
            "Имя* (буквы, цифры, пробел, дефис; начало с буквы): ",
            [](const std::string& val) { return core::ContactValidator::validateNamePart(val, true); },
            "Некорректное имя. Должно начинаться с буквы и не заканчиваться дефисом.",
            contact.firstName)) {
        out_ << "Добавление отменено.\n";
        return;
    }

    if (!promptTextField(
            "Отчество (необязательно, Enter чтобы пропустить): ",
            [](const std::string& val) { return core::ContactValidator::validateNamePart(val, false); },
            "Некорректное отчество. Должно начинаться с буквы и не заканчиваться дефисом.",
            contact.middleName)) {
        out_ << "Добавление отменено.\n";
        return;
    }

    if (!promptBirthDate(contact.birthDate, true)) {
        out_ << "Добавление отменено.\n";
        return;
    }

    if (!promptTextField(
            "E-mail* (латиница и цифры, например user@mail.ru): ",
            [](const std::string& val) { return core::ContactValidator::validateEmail(val); },
            "Некорректный e-mail. Пример: ivan123@mail.ru.",
            contact.email)) {
        out_ << "Добавление отменено.\n";
        return;
    }

    if (!promptTextField(
            "Адрес (необязательно, Enter чтобы пропустить): ",
            [](const std::string& val) { return core::ContactValidator::validateAddress(val); },
            "Некорректный адрес. Допустимы буквы, цифры, пробелы и знаки: . , - / № # ( ).",
            contact.address)) {
        out_ << "Добавление отменено.\n";
        return;
    }

    out_ << "Необходимо добавить минимум один номер телефона.\n";
    while (true) {
        const auto phoneOpt = promptPhoneNumber();
        if (!phoneOpt.has_value()) {
            out_ << "Добавление отменено.\n";
            return;
        }
        contact.phones.push_back(*phoneOpt);

        std::string moreLine;
        if (!readLine("Добавить еще один номер? (д/н): ", moreLine)) {
            out_ << "Добавление отменено.\n";
            return;
        }
        if (!isYesInput(moreLine)) {
            break;
        }
    }

    std::uint64_t createdId = 0;
    const core::ValidationResult result = service_.addContact(contact, &createdId);
    if (!result.isValid) {
        printValidationErrors(result);
        return;
    }

    out_ << "Контакт успешно добавлен (ID: " << createdId << ").\n";
}

void CliApp::handleEdit() {
    out_ << "\n--- Редактирование контакта ---\n";
    const auto idOpt = readId("Введите ID контакта (Enter или 0 - отмена): ");
    if (!idOpt.has_value()) {
        return;
    }

    const auto existing = service_.getContactById(*idOpt);
    if (!existing.has_value()) {
        out_ << "Контакт с ID " << *idOpt << " не найден.\n";
        return;
    }

    core::Contact draft = *existing;
    while (true) {
        out_ << "\nТекущие данные контакта:\n";
        printContactCard(draft);
        out_ << "Что изменить?\n"
             << "1. Фамилия\n"
             << "2. Имя\n"
             << "3. Отчество (введите '-' для очистки)\n"
             << "4. Дата рождения (введите '-' для очистки)\n"
             << "5. E-mail\n"
             << "6. Адрес (введите '-' для очистки)\n"
             << "7. Добавить номер телефона\n"
             << "8. Изменить номер телефона\n"
             << "9. Удалить номер телефона\n"
             << "0. Сохранить изменения\n"
             << "10. Выйти без сохранения\n";

        std::string line;
        if (!readLine("Выберите действие: ", line)) {
            return;
        }
        const auto choice = parseMenuChoice(line);
        if (!choice.has_value()) {
            out_ << "Введите число от 0 до 10.\n";
            continue;
        }

        switch (*choice) {
        case 1: {
            std::string val;
            if (promptTextField(
                    "Новая фамилия: ",
                    [](const std::string& s) { return core::ContactValidator::validateNamePart(s, true); },
                    "Некорректная фамилия.", val)) {
                draft.lastName = core::ContactValidator::normalizeSpaces(val);
            }
            break;
        }
        case 2: {
            std::string val;
            if (promptTextField(
                    "Новое имя: ",
                    [](const std::string& s) { return core::ContactValidator::validateNamePart(s, true); },
                    "Некорректное имя.", val)) {
                draft.firstName = core::ContactValidator::normalizeSpaces(val);
            }
            break;
        }
        case 3: {
            std::string val;
            if (promptTextField(
                    "Новое отчество ('-' чтобы очистить): ",
                    [](const std::string& s) {
                        return core::text::trim(s) == "-" ||
                               core::ContactValidator::validateNamePart(s, false);
                    },
                    "Некорректное отчество.", val)) {
                draft.middleName = (core::text::trim(val) == "-")
                    ? std::string{}
                    : core::ContactValidator::normalizeSpaces(val);
            }
            break;
        }
        case 4: {
            std::string rawDate;
            while (true) {
                if (!readLine("Новая дата рождения ДД.ММ.ГГГГ ('-' чтобы очистить, '!отмена' - назад): ", rawDate)) {
                    return;
                }
                if (isCancelInput(rawDate)) {
                    break;
                }
                const std::string trimmed = core::text::trim(rawDate);
                if (trimmed == "-") {
                    draft.birthDate.reset();
                    break;
                }
                const auto parsed = core::Date::fromString(trimmed);
                if (!parsed.has_value() || !core::ContactValidator::validateBirthDate(*parsed)) {
                    out_ << "Некорректная дата. Формат ДД.ММ.ГГГГ, строго меньше сегодняшней.\n";
                    continue;
                }
                draft.birthDate = *parsed;
                break;
            }
            break;
        }
        case 5: {
            std::string val;
            if (promptTextField(
                    "Новый e-mail: ",
                    [](const std::string& s) { return core::ContactValidator::validateEmail(s); },
                    "Некорректный e-mail.", val)) {
                draft.email = core::ContactValidator::normalizeEmail(val);
            }
            break;
        }
        case 6: {
            std::string val;
            if (promptTextField(
                    "Новый адрес ('-' чтобы очистить): ",
                    [](const std::string& s) {
                        return core::text::trim(s) == "-" ||
                               core::ContactValidator::validateAddress(s);
                    },
                    "Некорректный адрес.", val)) {
                draft.address = (core::text::trim(val) == "-")
                    ? std::string{}
                    : core::ContactValidator::normalizeSpaces(val);
            }
            break;
        }
        case 7: {
            if (const auto phoneOpt = promptPhoneNumber(); phoneOpt.has_value()) {
                draft.phones.push_back(*phoneOpt);
            }
            break;
        }
        case 8: {
            if (draft.phones.empty()) {
                out_ << "У контакта нет номеров.\n";
                break;
            }
            for (std::size_t i = 0; i < draft.phones.size(); ++i) {
                out_ << "  " << (i + 1) << ". ["
                     << core::phoneTypeToDisplayString(draft.phones[i].type) << "] "
                     << draft.phones[i].number << "\n";
            }
            std::string idxLine;
            if (!readLine("Номер строки для изменения: ", idxLine)) {
                return;
            }
            const auto idxOpt = parseMenuChoice(idxLine);
            if (!idxOpt.has_value() || *idxOpt < 1 ||
                static_cast<std::size_t>(*idxOpt) > draft.phones.size()) {
                out_ << "Неверный номер строки.\n";
                break;
            }
            if (const auto updatedPhone = promptPhoneNumber(); updatedPhone.has_value()) {
                draft.phones[static_cast<std::size_t>(*idxOpt - 1)] = *updatedPhone;
            }
            break;
        }
        case 9: {
            if (draft.phones.size() <= 1) {
                out_ << "Нельзя удалить единственный номер телефона (должен остаться минимум 1).\n";
                break;
            }
            for (std::size_t i = 0; i < draft.phones.size(); ++i) {
                out_ << "  " << (i + 1) << ". ["
                     << core::phoneTypeToDisplayString(draft.phones[i].type) << "] "
                     << draft.phones[i].number << "\n";
            }
            std::string idxLine;
            if (!readLine("Номер строки для удаления: ", idxLine)) {
                return;
            }
            const auto idxOpt = parseMenuChoice(idxLine);
            if (!idxOpt.has_value() || *idxOpt < 1 ||
                static_cast<std::size_t>(*idxOpt) > draft.phones.size()) {
                out_ << "Неверный номер строки.\n";
                break;
            }
            draft.phones.erase(draft.phones.begin() + (*idxOpt - 1));
            break;
        }
        case 0: {
            const core::ValidationResult result = service_.updateContact(draft);
            if (!result.isValid) {
                printValidationErrors(result);
                break;
            }
            out_ << "Контакт успешно обновлен.\n";
            return;
        }
        case 10:
            out_ << "Изменения отменены.\n";
            return;
        default:
            out_ << "Выберите пункт от 0 до 10.\n";
            break;
        }
    }
}

void CliApp::handleDelete() {
    out_ << "\n--- Удаление контакта ---\n";
    const auto idOpt = readId("Введите ID контакта (Enter или 0 - отмена): ");
    if (!idOpt.has_value()) {
        return;
    }

    const auto existing = service_.getContactById(*idOpt);
    if (!existing.has_value()) {
        out_ << "Контакт с ID " << *idOpt << " не найден.\n";
        return;
    }

    printContactCard(*existing);
    std::string confirmLine;
    if (!readLine("Подтвердите удаление (д/н): ", confirmLine)) {
        return;
    }
    if (!isYesInput(confirmLine)) {
        out_ << "Удаление отменено.\n";
        return;
    }

    if (service_.deleteContact(*idOpt)) {
        out_ << "Контакт удален.\n";
    } else {
        out_ << "Не удалось удалить контакт.\n";
    }
}

void CliApp::printContacts(const std::vector<core::Contact>& contacts) const {
    if (contacts.empty()) {
        out_ << "Список контактов пуст.\n";
        return;
    }
    for (const auto& contact : contacts) {
        printContactCard(contact);
    }
}

void CliApp::printContactCard(const core::Contact& contact) const {
    out_ << "[ID: " << contact.id << "] " << contact.fullName() << "\n"
         << "  Дата рождения: "
         << (contact.birthDate.has_value() ? contact.birthDate->toString() : "(не указана)") << "\n"
         << "  E-mail:        " << contact.email << "\n"
         << "  Адрес:         " << (contact.address.empty() ? "(не указан)" : contact.address) << "\n"
         << "  Телефоны:\n";
    for (const auto& phone : contact.phones) {
        out_ << "    - [" << core::phoneTypeToDisplayString(phone.type) << "] "
             << phone.number << "\n";
    }
}

void CliApp::printValidationErrors(const core::ValidationResult& result) const {
    out_ << "Ошибки проверки данных:\n";
    for (const auto& [field, msg] : result.fieldErrors) {
        out_ << "  * " << field << ": " << msg << "\n";
    }
}

bool CliApp::readLine(const std::string& prompt, std::string& outValue) {
    out_ << prompt << std::flush;
    if (!std::getline(in_, outValue)) {
        return false;
    }
    if (!outValue.empty() && outValue.back() == '\r') {
        outValue.pop_back();
    }
    return true;
}

std::optional<std::uint64_t> CliApp::readId(const std::string& prompt) {
    while (true) {
        std::string line;
        if (!readLine(prompt, line)) {
            return std::nullopt;
        }
        const std::string trimmed = core::text::trim(line);
        if (trimmed.empty() || trimmed == "0" || isCancelInput(trimmed)) {
            return std::nullopt;
        }
        const auto parsed = parsePositiveUint64(trimmed);
        if (!parsed.has_value()) {
            out_ << "Введите положительный числовой ID (или Enter для отмены).\n";
            continue;
        }
        return *parsed;
    }
}

std::optional<core::PhoneType> CliApp::promptPhoneType(bool allowSkip) {
    while (true) {
        const std::string prompt = allowSkip
            ? "Тип телефона (1-Рабочий, 2-Домашний, 3-Служебный, Enter - любой): "
            : "Тип телефона (1-Рабочий, 2-Домашний, 3-Служебный, Enter - Рабочий): ";
        std::string line;
        if (!readLine(prompt, line)) {
            return std::nullopt;
        }
        const std::string trimmed = core::text::trim(line);
        if (trimmed.empty()) {
            if (allowSkip) {
                return std::nullopt;
            }
            return core::PhoneType::Work;
        }
        if (const auto typeOpt = core::phoneTypeFromString(trimmed); typeOpt.has_value()) {
            return *typeOpt;
        }
        out_ << "Неизвестный тип телефона. Выберите 1, 2 или 3.\n";
    }
}

std::optional<core::PhoneNumber> CliApp::promptPhoneNumber() {
    while (true) {
        std::string typeLine;
        const std::string typePrompt =
            "Тип телефона (1-Рабочий, 2-Домашний, 3-Служебный, Enter - Рабочий, '!отмена' - назад): ";
        if (!readLine(typePrompt, typeLine)) {
            return std::nullopt;
        }
        if (isCancelInput(typeLine)) {
            return std::nullopt;
        }

        core::PhoneType chosenType = core::PhoneType::Work;
        const std::string trimmedType = core::text::trim(typeLine);
        if (!trimmedType.empty()) {
            const auto typeOpt = core::phoneTypeFromString(trimmedType);
            if (!typeOpt.has_value()) {
                out_ << "Неизвестный тип телефона. Выберите 1, 2 или 3.\n";
                continue;
            }
            chosenType = *typeOpt;
        }

        while (true) {
            std::string numLine;
            if (!readLine("Номер телефона (+78121234567, 8(812)123-45-67 и др.): ", numLine)) {
                return std::nullopt;
            }
            if (isCancelInput(numLine)) {
                return std::nullopt;
            }
            const std::string normalized = core::ContactValidator::normalizeSpaces(numLine);
            if (!core::ContactValidator::validatePhone(normalized)) {
                out_ << "Неверный формат номера. Допустимо:\n"
                     << "  +78121234567, 88121234567,\n"
                     << "  +7(812)1234567, 8(812)1234567,\n"
                     << "  +7(812)123-45-67, 8(812)123-45-67.\n";
                continue;
            }
            return core::PhoneNumber{chosenType, normalized};
        }
    }
}

bool CliApp::promptTextField(const std::string& label,
                             const std::function<bool(const std::string&)>& validator,
                             const std::string& errorHint,
                             std::string& outValue) {
    while (true) {
        std::string line;
        if (!readLine(label, line)) {
            return false;
        }
        if (isCancelInput(line)) {
            return false;
        }
        if (!validator(line)) {
            out_ << errorHint << "\n";
            continue;
        }
        outValue = core::ContactValidator::normalizeSpaces(line);
        return true;
    }
}

bool CliApp::promptBirthDate(std::optional<core::Date>& outDate, bool allowEmpty) {
    while (true) {
        std::string line;
        if (!readLine("Дата рождения (ДД.ММ.ГГГГ, Enter чтобы пропустить): ", line)) {
            return false;
        }
        if (isCancelInput(line)) {
            return false;
        }
        const std::string trimmed = core::text::trim(line);
        if (trimmed.empty()) {
            if (allowEmpty) {
                outDate.reset();
                return true;
            }
            out_ << "Дата рождения обязательна.\n";
            continue;
        }
        const auto parsed = core::Date::fromString(trimmed);
        if (!parsed.has_value() || !core::ContactValidator::validateBirthDate(*parsed)) {
            out_ << "Некорректная дата. Формат ДД.ММ.ГГГГ, реальная дата строго меньше сегодняшней.\n";
            continue;
        }
        outDate = *parsed;
        return true;
    }
}

}
