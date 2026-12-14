#pragma once

#include "core/Contact.hpp"

#include <QAbstractTableModel>

#include <cstdint>
#include <vector>

namespace phonebook::gui {

class ContactTableModel final : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column {
        LastNameColumn = 0,
        FirstNameColumn,
        MiddleNameColumn,
        BirthDateColumn,
        EmailColumn,
        AddressColumn,
        PhonesColumn,
        ColumnCount
    };

    enum Role {
        ContactIdRole = Qt::UserRole + 1,
        SortRole = Qt::UserRole + 2
    };

    explicit ContactTableModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section,
                        Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void setContacts(std::vector<core::Contact> contacts);
    const core::Contact& contactAt(int row) const;
    int contactCount() const;
    int findRowById(std::uint64_t id) const;

private:
    std::vector<core::Contact> contacts_;
};

}
