#pragma once

#include "core/SearchAndSort.hpp"

#include <QSortFilterProxyModel>

namespace phonebook::gui {

class ContactFilterProxyModel final : public QSortFilterProxyModel {
    Q_OBJECT

public:
    explicit ContactFilterProxyModel(QObject* parent = nullptr);

    void setSearchCriteria(const core::ContactSearchCriteria& criteria);
    const core::ContactSearchCriteria& searchCriteria() const;

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;
    bool lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const override;

private:
    core::ContactSearchCriteria criteria_;
};

}
