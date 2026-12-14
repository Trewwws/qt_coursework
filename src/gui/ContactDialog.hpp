#pragma once

#include "core/Contact.hpp"
#include "core/ContactValidator.hpp"

#include <QDialog>

#include <cstdint>
#include <vector>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QVBoxLayout;
class QWidget;

namespace phonebook::gui {

class ContactDialog final : public QDialog {
    Q_OBJECT

public:
    explicit ContactDialog(QWidget* parent = nullptr);

    void setContact(const core::Contact& contact);
    core::Contact getContact() const;
    bool tryAccept();

private:
    struct PhoneRow {
        QWidget* container = nullptr;
        QComboBox* typeCombo = nullptr;
        QLineEdit* numberEdit = nullptr;
        QPushButton* removeButton = nullptr;
        QLabel* errorLabel = nullptr;
    };

    std::uint64_t contactId_ = 0;
    core::ContactValidator validator_;
    core::Contact normalizedContact_;
    bool acceptedValid_ = false;

    QLineEdit* lastNameEdit_ = nullptr;
    QLabel* lastNameError_ = nullptr;
    QLineEdit* firstNameEdit_ = nullptr;
    QLabel* firstNameError_ = nullptr;
    QLineEdit* middleNameEdit_ = nullptr;
    QLabel* middleNameError_ = nullptr;
    QCheckBox* hasBirthDateCheck_ = nullptr;
    QDateEdit* birthDateEdit_ = nullptr;
    QLabel* birthDateError_ = nullptr;
    QLineEdit* emailEdit_ = nullptr;
    QLabel* emailError_ = nullptr;
    QLineEdit* addressEdit_ = nullptr;
    QLabel* addressError_ = nullptr;

    QVBoxLayout* phoneRowsLayout_ = nullptr;
    QLabel* phonesError_ = nullptr;
    QPushButton* addPhoneButton_ = nullptr;
    QDialogButtonBox* buttonBox_ = nullptr;
    std::vector<PhoneRow> phoneRows_;

    void setupUi();
    void addPhoneRow(core::PhoneType type = core::PhoneType::Work,
                     const QString& number = QString());
    void removePhoneRow(QWidget* container);
    void clearPhoneRows();
    void clearErrors();
    void applyValidationErrors(const core::ValidationResult& result);
    core::Contact buildContactFromInputs() const;
};

}
