#include "gui/ContactTableModel.hpp"

#include "core/PhoneType.hpp"

#include <QDate>
#include <QStringList>

#include <stdexcept>
#include <utility>

namespace phonebook::gui {

namespace {

QString formatPhonesInline(const std::vector<core::PhoneNumber>& phones) {
    QStringList parts;
    parts.reserve(static_cast<int>(phones.size()));
    for (const auto& phone : phones) {
        parts.push_back(QString("%1 (%2)")
                            .arg(QString::fromStdString(phone.number),
                                 QString::fromStdString(core::phoneTypeToDisplayString(phone.type))));
    }
    return parts.join("; ");
}

QString formatPhonesMultiline(const std::vector<core::PhoneNumber>& phones) {
    QStringList parts;
    parts.reserve(static_cast<int>(phones.size()));
    for (const auto& phone : phones) {
        parts.push_back(QString("%1: %2")
                            .arg(QString::fromStdString(core::phoneTypeToDisplayString(phone.type)),
                                 QString::fromStdString(phone.number)));
    }
    return parts.join("\n");
}

}

ContactTableModel::ContactTableModel(QObject* parent)
    : QAbstractTableModel(parent) {}

int ContactTableModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(contacts_.size());
}

int ContactTableModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return ColumnCount;
}

QVariant ContactTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 ||
        index.row() >= static_cast<int>(contacts_.size()) ||
        index.column() < 0 || index.column() >= ColumnCount) {
        return {};
    }

    const core::Contact& contact = contacts_[static_cast<std::size_t>(index.row())];

    if (role == ContactIdRole) {
        return QVariant::fromValue(static_cast<qulonglong>(contact.id));
    }

    if (role == Qt::TextAlignmentRole) {
        if (index.column() == BirthDateColumn) {
            return static_cast<int>(Qt::AlignCenter | Qt::AlignVCenter);
        }
        return static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter);
    }

    if (role == SortRole) {
        switch (index.column()) {
        case LastNameColumn:
            return QString::fromStdString(contact.lastName);
        case FirstNameColumn:
            return QString::fromStdString(contact.firstName);
        case MiddleNameColumn:
            return QString::fromStdString(contact.middleName);
        case BirthDateColumn:
            if (!contact.birthDate.has_value()) {
                return QDate();
            }
            return QDate(contact.birthDate->year,
                         contact.birthDate->month,
                         contact.birthDate->day);
        case EmailColumn:
            return QString::fromStdString(contact.email);
        case AddressColumn:
            return QString::fromStdString(contact.address);
        case PhonesColumn:
            return contact.phones.empty()
                ? QString()
                : QString::fromStdString(contact.phones.front().number);
        default:
            return {};
        }
    }

    if (role == Qt::ToolTipRole) {
        switch (index.column()) {
        case AddressColumn:
            return contact.address.empty()
                ? QVariant()
                : QVariant(QString::fromStdString(contact.address));
        case EmailColumn:
            return QString::fromStdString(contact.email);
        case PhonesColumn:
            return contact.phones.empty()
                ? QVariant()
                : QVariant(formatPhonesMultiline(contact.phones));
        default:
            return {};
        }
    }

    if (role != Qt::DisplayRole) {
        return {};
    }

    switch (index.column()) {
    case LastNameColumn:
        return QString::fromStdString(contact.lastName);
    case FirstNameColumn:
        return QString::fromStdString(contact.firstName);
    case MiddleNameColumn:
        return QString::fromStdString(contact.middleName);
    case BirthDateColumn:
        return contact.birthDate.has_value()
            ? QString::fromStdString(contact.birthDate->toString())
            : QString();
    case EmailColumn:
        return QString::fromStdString(contact.email);
    case AddressColumn:
        return QString::fromStdString(contact.address);
    case PhonesColumn:
        return formatPhonesInline(contact.phones);
    default:
        return {};
    }
}

QVariant ContactTableModel::headerData(int section,
                                       Qt::Orientation orientation,
                                       int role) const {
    if (role != Qt::DisplayRole) {
        return {};
    }
    if (orientation == Qt::Vertical) {
        return section + 1;
    }

    switch (section) {
    case LastNameColumn:
        return QString("Фамилия");
    case FirstNameColumn:
        return QString("Имя");
    case MiddleNameColumn:
        return QString("Отчество");
    case BirthDateColumn:
        return QString("Дата рождения");
    case EmailColumn:
        return QString("E-mail");
    case AddressColumn:
        return QString("Адрес");
    case PhonesColumn:
        return QString("Телефоны");
    default:
        return {};
    }
}

void ContactTableModel::setContacts(std::vector<core::Contact> contacts) {
    beginResetModel();
    contacts_ = std::move(contacts);
    endResetModel();
}

const core::Contact& ContactTableModel::contactAt(int row) const {
    if (row < 0 || row >= static_cast<int>(contacts_.size())) {
        throw std::out_of_range("ContactTableModel row out of range");
    }
    return contacts_[static_cast<std::size_t>(row)];
}

int ContactTableModel::contactCount() const {
    return static_cast<int>(contacts_.size());
}

int ContactTableModel::findRowById(std::uint64_t id) const {
    for (std::size_t i = 0; i < contacts_.size(); ++i) {
        if (contacts_[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

}
