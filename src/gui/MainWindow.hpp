#pragma once

#include "core/PhoneBookService.hpp"
#include "gui/ContactFilterProxyModel.hpp"
#include "gui/ContactTableModel.hpp"

#include <QMainWindow>
#include <QString>

#include <cstdint>
#include <optional>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableView;
class QTextBrowser;

namespace phonebook::gui {

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(core::PhoneBookService& service,
               QString storageDescription,
               QWidget* parent = nullptr);

    void refreshTable();

private:
    core::PhoneBookService& service_;
    QString storageDescription_;

    ContactTableModel* tableModel_ = nullptr;
    ContactFilterProxyModel* proxyModel_ = nullptr;
    QTableView* tableView_ = nullptr;

    QPushButton* addButton_ = nullptr;
    QPushButton* editButton_ = nullptr;
    QPushButton* deleteButton_ = nullptr;
    QPushButton* refreshButton_ = nullptr;
    QPushButton* resetFiltersButton_ = nullptr;

    QLineEdit* generalSearchEdit_ = nullptr;
    QLineEdit* lastNameFilterEdit_ = nullptr;
    QLineEdit* firstNameFilterEdit_ = nullptr;
    QLineEdit* middleNameFilterEdit_ = nullptr;
    QLineEdit* emailFilterEdit_ = nullptr;
    QLineEdit* phoneFilterEdit_ = nullptr;
    QComboBox* phoneTypeFilterCombo_ = nullptr;
    QLineEdit* addressFilterEdit_ = nullptr;
    QCheckBox* birthDateFilterCheck_ = nullptr;
    QDateEdit* birthDateFilterEdit_ = nullptr;

    QTextBrowser* detailsBrowser_ = nullptr;
    QLabel* countStatusLabel_ = nullptr;
    QLabel* storageStatusLabel_ = nullptr;

    void setupUi();
    void applyFilters();
    void resetFilters();
    void updateDetailsPanel();
    void updateActionStates();
    void updateStatusCount();
    std::optional<core::Contact> selectedContact() const;
    void selectContactById(std::uint64_t id);

    void handleAddContact();
    void handleEditContact();
    void handleDeleteContact();
};

}
