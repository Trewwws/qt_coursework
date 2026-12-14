#include "gui/ContactDialog.hpp"

#include "core/PhoneType.hpp"

#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace phonebook::gui {

namespace {

void setInputError(QWidget* input, QLabel* errorLabel, const QString& message) {
    if (message.isEmpty()) {
        if (input != nullptr) {
            input->setStyleSheet(QString());
        }
        if (errorLabel != nullptr) {
            errorLabel->clear();
            errorLabel->hide();
        }
        return;
    }

    if (input != nullptr) {
        input->setStyleSheet("border: 1px solid #c62828; background-color: #fff5f5;");
    }
    if (errorLabel != nullptr) {
        errorLabel->setText(message);
        errorLabel->show();
    }
}

QLabel* createErrorLabel(QWidget* parent) {
    auto* label = new QLabel(parent);
    label->setStyleSheet("color: #c62828; font-size: 11px;");
    label->setWordWrap(true);
    label->hide();
    return label;
}

QWidget* wrapInputWithError(QWidget* input, QLabel* errorLabel, QWidget* parent) {
    auto* container = new QWidget(parent);
    auto* layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    layout->addWidget(input);
    layout->addWidget(errorLabel);
    return container;
}

}

ContactDialog::ContactDialog(QWidget* parent)
    : QDialog(parent) {
    setupUi();
    addPhoneRow();
}

void ContactDialog::setupUi() {
    setWindowTitle("Добавить контакт");
    setModal(true);
    resize(560, 600);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    auto* formLayout = new QFormLayout();
    formLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignTop);
    formLayout->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    lastNameEdit_ = new QLineEdit(this);
    lastNameEdit_->setPlaceholderText("Иванов");
    lastNameError_ = createErrorLabel(this);
    formLayout->addRow("Фамилия *:", wrapInputWithError(lastNameEdit_, lastNameError_, this));

    firstNameEdit_ = new QLineEdit(this);
    firstNameEdit_->setPlaceholderText("Иван");
    firstNameError_ = createErrorLabel(this);
    formLayout->addRow("Имя *:", wrapInputWithError(firstNameEdit_, firstNameError_, this));

    middleNameEdit_ = new QLineEdit(this);
    middleNameEdit_->setPlaceholderText("Иванович (необязательно)");
    middleNameError_ = createErrorLabel(this);
    formLayout->addRow("Отчество:", wrapInputWithError(middleNameEdit_, middleNameError_, this));

    hasBirthDateCheck_ = new QCheckBox("Указать дату рождения", this);
    birthDateEdit_ = new QDateEdit(this);
    birthDateEdit_->setCalendarPopup(true);
    birthDateEdit_->setDisplayFormat("dd.MM.yyyy");
    birthDateEdit_->setMinimumDate(QDate(1753, 1, 1));
    birthDateEdit_->setMaximumDate(QDate::currentDate().addDays(-1));
    birthDateEdit_->setDate(QDate(1990, 1, 1));
    birthDateEdit_->setEnabled(false);
    if (birthDateEdit_->calendarWidget() != nullptr) {
        birthDateEdit_->calendarWidget()->setFirstDayOfWeek(Qt::Monday);
    }

    auto* dateRowContainer = new QWidget(this);
    auto* dateRowLayout = new QHBoxLayout(dateRowContainer);
    dateRowLayout->setContentsMargins(0, 0, 0, 0);
    dateRowLayout->addWidget(hasBirthDateCheck_);
    dateRowLayout->addWidget(birthDateEdit_, 1);
    birthDateError_ = createErrorLabel(this);
    formLayout->addRow("Дата рождения:", wrapInputWithError(dateRowContainer, birthDateError_, this));

    emailEdit_ = new QLineEdit(this);
    emailEdit_->setPlaceholderText("ivan123@mail.ru");
    emailError_ = createErrorLabel(this);
    formLayout->addRow("E-mail *:", wrapInputWithError(emailEdit_, emailError_, this));

    addressEdit_ = new QLineEdit(this);
    addressEdit_->setPlaceholderText("г. Санкт-Петербург, ул. Мира, д. 1");
    addressError_ = createErrorLabel(this);
    formLayout->addRow("Адрес:", wrapInputWithError(addressEdit_, addressError_, this));

    mainLayout->addLayout(formLayout);

    auto* phonesGroup = new QGroupBox("Телефоны *", this);
    auto* phonesGroupLayout = new QVBoxLayout(phonesGroup);

    auto* scrollArea = new QScrollArea(phonesGroup);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setMinimumHeight(150);

    auto* scrollContent = new QWidget(scrollArea);
    phoneRowsLayout_ = new QVBoxLayout(scrollContent);
    phoneRowsLayout_->setContentsMargins(0, 0, 0, 0);
    phoneRowsLayout_->setSpacing(6);
    phoneRowsLayout_->addStretch(1);
    scrollArea->setWidget(scrollContent);

    phonesError_ = createErrorLabel(phonesGroup);
    addPhoneButton_ = new QPushButton("+ Добавить номер", phonesGroup);

    phonesGroupLayout->addWidget(scrollArea, 1);
    phonesGroupLayout->addWidget(phonesError_);
    phonesGroupLayout->addWidget(addPhoneButton_, 0, Qt::AlignLeft);

    mainLayout->addWidget(phonesGroup, 1);

    auto* requiredHint = new QLabel("* Обязательные поля", this);
    requiredHint->setStyleSheet("color: #666666; font-size: 11px;");
    mainLayout->addWidget(requiredHint);

    buttonBox_ = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    buttonBox_->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttonBox_->button(QDialogButtonBox::Cancel)->setText("Отмена");
    mainLayout->addWidget(buttonBox_);

    connect(hasBirthDateCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        birthDateEdit_->setEnabled(checked);
        setInputError(birthDateEdit_, birthDateError_, QString());
    });
    connect(birthDateEdit_, &QDateEdit::dateChanged, this, [this]() {
        setInputError(birthDateEdit_, birthDateError_, QString());
    });
    connect(lastNameEdit_, &QLineEdit::textChanged, this, [this]() {
        setInputError(lastNameEdit_, lastNameError_, QString());
    });
    connect(firstNameEdit_, &QLineEdit::textChanged, this, [this]() {
        setInputError(firstNameEdit_, firstNameError_, QString());
    });
    connect(middleNameEdit_, &QLineEdit::textChanged, this, [this]() {
        setInputError(middleNameEdit_, middleNameError_, QString());
    });
    connect(emailEdit_, &QLineEdit::textChanged, this, [this]() {
        setInputError(emailEdit_, emailError_, QString());
    });
    connect(addressEdit_, &QLineEdit::textChanged, this, [this]() {
        setInputError(addressEdit_, addressError_, QString());
    });
    connect(addPhoneButton_, &QPushButton::clicked, this, [this]() {
        addPhoneRow();
        setInputError(nullptr, phonesError_, QString());
    });
    connect(buttonBox_, &QDialogButtonBox::accepted, this, [this]() {
        tryAccept();
    });
    connect(buttonBox_, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void ContactDialog::addPhoneRow(core::PhoneType type, const QString& number) {
    auto* container = new QWidget(this);
    auto* rowWrapperLayout = new QVBoxLayout(container);
    rowWrapperLayout->setContentsMargins(0, 0, 0, 0);
    rowWrapperLayout->setSpacing(2);

    auto* rowLayout = new QHBoxLayout();
    rowLayout->setContentsMargins(0, 0, 0, 0);
    rowLayout->setSpacing(6);

    auto* typeCombo = new QComboBox(container);
    typeCombo->addItem("Рабочий", static_cast<int>(core::PhoneType::Work));
    typeCombo->addItem("Домашний", static_cast<int>(core::PhoneType::Home));
    typeCombo->addItem("Служебный", static_cast<int>(core::PhoneType::Service));
    const int comboIndex = typeCombo->findData(static_cast<int>(type));
    if (comboIndex >= 0) {
        typeCombo->setCurrentIndex(comboIndex);
    }

    auto* numberEdit = new QLineEdit(container);
    numberEdit->setPlaceholderText("+7(812)123-45-67");
    numberEdit->setText(number);

    auto* removeButton = new QPushButton("Удалить", container);
    auto* errorLabel = createErrorLabel(container);

    rowLayout->addWidget(typeCombo);
    rowLayout->addWidget(numberEdit, 1);
    rowLayout->addWidget(removeButton);
    rowWrapperLayout->addLayout(rowLayout);
    rowWrapperLayout->addWidget(errorLabel);

    const int insertPos = std::max(0, phoneRowsLayout_->count() - 1);
    phoneRowsLayout_->insertWidget(insertPos, container);

    PhoneRow row{container, typeCombo, numberEdit, removeButton, errorLabel};
    phoneRows_.push_back(row);

    connect(numberEdit, &QLineEdit::textChanged, this, [numberEdit, errorLabel, this]() {
        setInputError(numberEdit, errorLabel, QString());
        setInputError(nullptr, phonesError_, QString());
    });
    connect(removeButton, &QPushButton::clicked, this, [this, container]() {
        removePhoneRow(container);
    });
}

void ContactDialog::removePhoneRow(QWidget* container) {
    for (auto it = phoneRows_.begin(); it != phoneRows_.end(); ++it) {
        if (it->container == container) {
            phoneRowsLayout_->removeWidget(container);
            container->deleteLater();
            phoneRows_.erase(it);
            break;
        }
    }
}

void ContactDialog::clearPhoneRows() {
    for (const auto& row : phoneRows_) {
        phoneRowsLayout_->removeWidget(row.container);
        row.container->deleteLater();
    }
    phoneRows_.clear();
}

void ContactDialog::clearErrors() {
    setInputError(lastNameEdit_, lastNameError_, QString());
    setInputError(firstNameEdit_, firstNameError_, QString());
    setInputError(middleNameEdit_, middleNameError_, QString());
    setInputError(birthDateEdit_, birthDateError_, QString());
    setInputError(emailEdit_, emailError_, QString());
    setInputError(addressEdit_, addressError_, QString());
    setInputError(nullptr, phonesError_, QString());
    for (const auto& row : phoneRows_) {
        setInputError(row.numberEdit, row.errorLabel, QString());
    }
}

void ContactDialog::applyValidationErrors(const core::ValidationResult& result) {
    clearErrors();

    auto findError = [&result](const std::string& key) -> QString {
        const auto it = result.fieldErrors.find(key);
        if (it == result.fieldErrors.end()) {
            return QString();
        }
        return QString::fromStdString(it->second);
    };

    if (const QString msg = findError("lastName"); !msg.isEmpty()) {
        setInputError(lastNameEdit_, lastNameError_, msg);
    }
    if (const QString msg = findError("firstName"); !msg.isEmpty()) {
        setInputError(firstNameEdit_, firstNameError_, msg);
    }
    if (const QString msg = findError("middleName"); !msg.isEmpty()) {
        setInputError(middleNameEdit_, middleNameError_, msg);
    }
    if (const QString msg = findError("birthDate"); !msg.isEmpty()) {
        setInputError(birthDateEdit_, birthDateError_, msg);
    }
    if (const QString msg = findError("email"); !msg.isEmpty()) {
        setInputError(emailEdit_, emailError_, msg);
    }
    if (const QString msg = findError("address"); !msg.isEmpty()) {
        setInputError(addressEdit_, addressError_, msg);
    }
    if (const QString msg = findError("phones"); !msg.isEmpty()) {
        setInputError(nullptr, phonesError_, msg);
    }

    for (std::size_t i = 0; i < phoneRows_.size(); ++i) {
        const QString msg = findError("phones[" + std::to_string(i) + "]");
        if (!msg.isEmpty()) {
            setInputError(phoneRows_[i].numberEdit, phoneRows_[i].errorLabel, msg);
        }
    }
}

core::Contact ContactDialog::buildContactFromInputs() const {
    core::Contact contact;
    contact.id = contactId_;
    contact.lastName = lastNameEdit_->text().toStdString();
    contact.firstName = firstNameEdit_->text().toStdString();
    contact.middleName = middleNameEdit_->text().toStdString();
    contact.email = emailEdit_->text().toStdString();
    contact.address = addressEdit_->text().toStdString();

    if (hasBirthDateCheck_->isChecked()) {
        const QDate date = birthDateEdit_->date();
        contact.birthDate = core::Date{date.day(), date.month(), date.year()};
    }

    contact.phones.reserve(phoneRows_.size());
    for (const auto& row : phoneRows_) {
        const auto type = static_cast<core::PhoneType>(row.typeCombo->currentData().toInt());
        contact.phones.push_back(core::PhoneNumber{type, row.numberEdit->text().toStdString()});
    }

    return contact;
}

void ContactDialog::setContact(const core::Contact& contact) {
    contactId_ = contact.id;
    acceptedValid_ = false;
    setWindowTitle(contact.id == 0 ? "Добавить контакт" : "Редактировать контакт");

    lastNameEdit_->setText(QString::fromStdString(contact.lastName));
    firstNameEdit_->setText(QString::fromStdString(contact.firstName));
    middleNameEdit_->setText(QString::fromStdString(contact.middleName));
    emailEdit_->setText(QString::fromStdString(contact.email));
    addressEdit_->setText(QString::fromStdString(contact.address));

    if (contact.birthDate.has_value()) {
        hasBirthDateCheck_->setChecked(true);
        birthDateEdit_->setEnabled(true);
        birthDateEdit_->setDate(QDate(contact.birthDate->year,
                                      contact.birthDate->month,
                                      contact.birthDate->day));
    } else {
        hasBirthDateCheck_->setChecked(false);
        birthDateEdit_->setEnabled(false);
        birthDateEdit_->setDate(QDate(1990, 1, 1));
    }

    clearPhoneRows();
    for (const auto& phone : contact.phones) {
        addPhoneRow(phone.type, QString::fromStdString(phone.number));
    }
    clearErrors();
}

core::Contact ContactDialog::getContact() const {
    if (acceptedValid_) {
        return normalizedContact_;
    }
    return buildContactFromInputs();
}

bool ContactDialog::tryAccept() {
    const core::Contact candidate = buildContactFromInputs();
    const core::ValidationResult result = validator_.validateContact(candidate);
    if (!result.isValid) {
        applyValidationErrors(result);
        return false;
    }

    normalizedContact_ = core::ContactValidator::normalizeContact(candidate);
    acceptedValid_ = true;
    accept();
    return true;
}

}
