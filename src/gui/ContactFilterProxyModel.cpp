#include "gui/ContactFilterProxyModel.hpp"

#include "core/PhoneBookService.hpp"
#include "core/TextUtils.hpp"
#include "gui/ContactTableModel.hpp"

#include <QDate>

namespace phonebook::gui {

namespace {

int compareTieBreakers(const core::Contact& lhs, const core::Contact& rhs) {
    if (const int c = core::text::compareCaseInsensitive(lhs.lastName, rhs.lastName); c != 0) {
        return c;
    }
    if (const int c = core::text::compareCaseInsensitive(lhs.firstName, rhs.firstName); c != 0) {
        return c;
    }
    if (const int c = core::text::compareCaseInsensitive(lhs.middleName, rhs.middleName); c != 0) {
        return c;
    }
    if (lhs.id < rhs.id) {
        return -1;
    }
    if (lhs.id > rhs.id) {
        return 1;
    }
    return 0;
}

}

ContactFilterProxyModel::ContactFilterProxyModel(QObject* parent)
    : QSortFilterProxyModel(parent) {
    setSortRole(ContactTableModel::SortRole);
    setDynamicSortFilter(true);
}

void ContactFilterProxyModel::setSearchCriteria(const core::ContactSearchCriteria& criteria) {
    criteria_ = criteria;
    invalidateFilter();
}

const core::ContactSearchCriteria& ContactFilterProxyModel::searchCriteria() const {
    return criteria_;
}

bool ContactFilterProxyModel::filterAcceptsRow(int sourceRow,
                                               const QModelIndex& sourceParent) const {
    const auto* model = qobject_cast<const ContactTableModel*>(sourceModel());
    if (model == nullptr || sourceRow < 0 || sourceRow >= model->rowCount(sourceParent)) {
        return false;
    }

    return core::PhoneBookService::matchesSearchCriteria(model->contactAt(sourceRow), criteria_);
}

bool ContactFilterProxyModel::lessThan(const QModelIndex& sourceLeft,
                                       const QModelIndex& sourceRight) const {
    const auto* model = qobject_cast<const ContactTableModel*>(sourceModel());
    if (model == nullptr || !sourceLeft.isValid() || !sourceRight.isValid()) {
        return QSortFilterProxyModel::lessThan(sourceLeft, sourceRight);
    }

    const core::Contact& lhs = model->contactAt(sourceLeft.row());
    const core::Contact& rhs = model->contactAt(sourceRight.row());
    const int column = sourceLeft.column();

    auto compareNullsLastResult = [this](bool lhsEmpty, bool rhsEmpty) -> int {
        if (lhsEmpty == rhsEmpty) {
            return 0;
        }
        if (lhsEmpty) {
            return sortOrder() == Qt::DescendingOrder ? -1 : 1;
        }
        return sortOrder() == Qt::AscendingOrder ? -1 : 1;
    };

    if (column == ContactTableModel::BirthDateColumn) {
        const QDate lhsDate = sourceLeft.data(ContactTableModel::SortRole).toDate();
        const QDate rhsDate = sourceRight.data(ContactTableModel::SortRole).toDate();
        const bool lhsEmpty = !lhsDate.isValid();
        const bool rhsEmpty = !rhsDate.isValid();

        if (lhsEmpty || rhsEmpty) {
            const int nullCmp = compareNullsLastResult(lhsEmpty, rhsEmpty);
            if (nullCmp != 0) {
                return nullCmp < 0;
            }
        } else if (lhsDate != rhsDate) {
            return lhsDate < rhsDate;
        }
    } else {
        auto getColumnText = [column](const core::Contact& c) -> std::string {
            switch (column) {
            case ContactTableModel::LastNameColumn:
                return c.lastName;
            case ContactTableModel::FirstNameColumn:
                return c.firstName;
            case ContactTableModel::MiddleNameColumn:
                return c.middleName;
            case ContactTableModel::EmailColumn:
                return c.email;
            case ContactTableModel::AddressColumn:
                return c.address;
            case ContactTableModel::PhonesColumn:
                return c.phones.empty() ? std::string{} : c.phones.front().number;
            default:
                return {};
            }
        };

        const bool isOptionalColumn =
            column == ContactTableModel::MiddleNameColumn ||
            column == ContactTableModel::AddressColumn ||
            column == ContactTableModel::PhonesColumn;

        const std::string lhsText = getColumnText(lhs);
        const std::string rhsText = getColumnText(rhs);

        if (isOptionalColumn && (lhsText.empty() || rhsText.empty())) {
            const int nullCmp = compareNullsLastResult(lhsText.empty(), rhsText.empty());
            if (nullCmp != 0) {
                return nullCmp < 0;
            }
        } else {
            const int cmp = core::text::compareCaseInsensitive(lhsText, rhsText);
            if (cmp != 0) {
                return cmp < 0;
            }
        }
    }

    const int tie = compareTieBreakers(lhs, rhs);
    return sortOrder() == Qt::AscendingOrder ? (tie < 0) : (tie > 0);
}

}
