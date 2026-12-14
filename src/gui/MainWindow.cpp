#include "gui/MainWindow.hpp"

#include "core/PhoneType.hpp"
#include "gui/ContactDialog.hpp"

#include <QAbstractItemView>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QTableView>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QWidget>

#include <exception>
#include <utility>

namespace phonebook::gui {

namespace {

QString formatValidationErrors(const core::ValidationResult& result) {
    QStringList lines;
    for (const auto& [field, message] : result.fieldErrors) {
        lines.push_back(QString::fromStdString(field + ": " + message));
    }
    return lines.join("\n");
}

QString formatContactHtml(const core::Contact& contact) {
    auto esc = [](const std::string& text) {
        return QString::fromStdString(text).toHtmlEscaped();
    };

    QString html;
    html += "<h3 style='margin-top: 0;'>" + esc(contact.fullName()) + "</h3>";
    html += "<p><b>ID:</b> " + QString::number(contact.id) + "<br/>";
    html += "<b>Фамилия:</b> " + esc(contact.lastName) + "<br/>";
    html += "<b>Имя:</b> " + esc(contact.firstName) + "<br/>";
    html += "<b>Отчество:</b> " +
            (contact.middleName.empty() ? QString("<i>не указано</i>") : esc(contact.middleName)) +
            "<br/>";
    html += "<b>Дата рождения:</b> " +
            (contact.birthDate.has_value()
                 ? QString::fromStdString(contact.birthDate->toString())
                 : QString("<i>не указана</i>")) +
            "<br/>";
    html += "<b>E-mail:</b> " + esc(contact.email) + "<br/>";
    html += "<b>Адрес:</b> " +
            (contact.address.empty() ? QString("<i>не указан</i>") : esc(contact.address)) +
            "</p>";

    html += "<p><b>Телефоны (" + QString::number(contact.phones.size()) + "):</b></p>";
    if (contact.phones.empty()) {
        html += "<p><i>Нет номеров</i></p>";
    } else {
        html += "<ul style='margin-top: 0; padding-left: 18px;'>";
        for (const auto& phone : contact.phones) {
            html += "<li><b>" +
                    esc(core::phoneTypeToDisplayString(phone.type)) +
                    ":</b> " + esc(phone.number) + "</li>";
        }
        html += "</ul>";
    }
    return html;
}

}

MainWindow::MainWindow(core::PhoneBookService& service,
                       QString storageDescription,
                       QWidget* parent)
    : QMainWindow(parent),
      service_(service),
      storageDescription_(std::move(storageDescription)) {
    setupUi();
    refreshTable();
}

void MainWindow::setupUi() {
    setWindowTitle("Телефонный справочник");
    resize(1180, 720);

    tableModel_ = new ContactTableModel(this);
    proxyModel_ = new ContactFilterProxyModel(this);
    proxyModel_->setSourceModel(tableModel_);

    auto* central = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setSpacing(8);

    auto* actionsLayout = new QHBoxLayout();
    addButton_ = new QPushButton("Добавить", central);
    editButton_ = new QPushButton("Редактировать", central);
    deleteButton_ = new QPushButton("Удалить", central);
    refreshButton_ = new QPushButton("Обновить", central);
    resetFiltersButton_ = new QPushButton("Сбросить фильтры", central);

    addButton_->setShortcut(QKeySequence::New);
    editButton_->setShortcut(QKeySequence("Ctrl+E"));
    deleteButton_->setShortcut(QKeySequence::Delete);
    refreshButton_->setShortcut(QKeySequence::Refresh);

    actionsLayout->addWidget(addButton_);
    actionsLayout->addWidget(editButton_);
    actionsLayout->addWidget(deleteButton_);
    actionsLayout->addWidget(refreshButton_);
    actionsLayout->addStretch(1);
    actionsLayout->addWidget(resetFiltersButton_);
    rootLayout->addLayout(actionsLayout);

    auto* filterGroup = new QGroupBox("Поиск и фильтрация", central);
    auto* filterLayout = new QGridLayout(filterGroup);
    filterLayout->setHorizontalSpacing(10);
    filterLayout->setVerticalSpacing(6);

    generalSearchEdit_ = new QLineEdit(filterGroup);
    generalSearchEdit_->setPlaceholderText("Быстрый поиск по всем полям (ФИО, телефон, email, адрес, дата)...");
    generalSearchEdit_->setClearButtonEnabled(true);

    lastNameFilterEdit_ = new QLineEdit(filterGroup);
    lastNameFilterEdit_->setPlaceholderText("Фамилия");
    lastNameFilterEdit_->setClearButtonEnabled(true);

    firstNameFilterEdit_ = new QLineEdit(filterGroup);
    firstNameFilterEdit_->setPlaceholderText("Имя");
    firstNameFilterEdit_->setClearButtonEnabled(true);

    middleNameFilterEdit_ = new QLineEdit(filterGroup);
    middleNameFilterEdit_->setPlaceholderText("Отчество");
    middleNameFilterEdit_->setClearButtonEnabled(true);

    emailFilterEdit_ = new QLineEdit(filterGroup);
    emailFilterEdit_->setPlaceholderText("E-mail");
    emailFilterEdit_->setClearButtonEnabled(true);

    phoneFilterEdit_ = new QLineEdit(filterGroup);
    phoneFilterEdit_->setPlaceholderText("Телефон");
    phoneFilterEdit_->setClearButtonEnabled(true);

    phoneTypeFilterCombo_ = new QComboBox(filterGroup);
    phoneTypeFilterCombo_->addItem("Все типы", -1);
    phoneTypeFilterCombo_->addItem("Рабочий", static_cast<int>(core::PhoneType::Work));
    phoneTypeFilterCombo_->addItem("Домашний", static_cast<int>(core::PhoneType::Home));
    phoneTypeFilterCombo_->addItem("Служебный", static_cast<int>(core::PhoneType::Service));

    addressFilterEdit_ = new QLineEdit(filterGroup);
    addressFilterEdit_->setPlaceholderText("Адрес");
    addressFilterEdit_->setClearButtonEnabled(true);

    birthDateFilterCheck_ = new QCheckBox("Дата рождения:", filterGroup);
    birthDateFilterEdit_ = new QDateEdit(filterGroup);
    birthDateFilterEdit_->setCalendarPopup(true);
    birthDateFilterEdit_->setDisplayFormat("dd.MM.yyyy");
    birthDateFilterEdit_->setDate(QDate(1990, 1, 1));
    birthDateFilterEdit_->setEnabled(false);
    if (birthDateFilterEdit_->calendarWidget() != nullptr) {
        birthDateFilterEdit_->calendarWidget()->setFirstDayOfWeek(Qt::Monday);
    }

    auto* dateFilterBox = new QWidget(filterGroup);
    auto* dateFilterLayout = new QHBoxLayout(dateFilterBox);
    dateFilterLayout->setContentsMargins(0, 0, 0, 0);
    dateFilterLayout->addWidget(birthDateFilterCheck_);
    dateFilterLayout->addWidget(birthDateFilterEdit_, 1);

    filterLayout->addWidget(new QLabel("Общий поиск:", filterGroup), 0, 0);
    filterLayout->addWidget(generalSearchEdit_, 0, 1, 1, 7);

    filterLayout->addWidget(new QLabel("Фамилия:", filterGroup), 1, 0);
    filterLayout->addWidget(lastNameFilterEdit_, 1, 1);
    filterLayout->addWidget(new QLabel("Имя:", filterGroup), 1, 2);
    filterLayout->addWidget(firstNameFilterEdit_, 1, 3);
    filterLayout->addWidget(new QLabel("Отчество:", filterGroup), 1, 4);
    filterLayout->addWidget(middleNameFilterEdit_, 1, 5);
    filterLayout->addWidget(new QLabel("E-mail:", filterGroup), 1, 6);
    filterLayout->addWidget(emailFilterEdit_, 1, 7);

    filterLayout->addWidget(new QLabel("Телефон:", filterGroup), 2, 0);
    filterLayout->addWidget(phoneFilterEdit_, 2, 1);
    filterLayout->addWidget(new QLabel("Тип:", filterGroup), 2, 2);
    filterLayout->addWidget(phoneTypeFilterCombo_, 2, 3);
    filterLayout->addWidget(new QLabel("Адрес:", filterGroup), 2, 4);
    filterLayout->addWidget(addressFilterEdit_, 2, 5);
    filterLayout->addWidget(dateFilterBox, 2, 6, 1, 2);

    rootLayout->addWidget(filterGroup);

    auto* splitter = new QSplitter(Qt::Horizontal, central);

    tableView_ = new QTableView(splitter);
    tableView_->setModel(proxyModel_);
    tableView_->setSortingEnabled(true);
    tableView_->sortByColumn(ContactTableModel::LastNameColumn, Qt::AscendingOrder);
    tableView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableView_->setSelectionMode(QAbstractItemView::SingleSelection);
    tableView_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableView_->setAlternatingRowColors(true);
    tableView_->verticalHeader()->setVisible(false);
    tableView_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    tableView_->horizontalHeader()->setStretchLastSection(true);
    tableView_->setColumnWidth(ContactTableModel::LastNameColumn, 130);
    tableView_->setColumnWidth(ContactTableModel::FirstNameColumn, 115);
    tableView_->setColumnWidth(ContactTableModel::MiddleNameColumn, 130);
    tableView_->setColumnWidth(ContactTableModel::BirthDateColumn, 115);
    tableView_->setColumnWidth(ContactTableModel::EmailColumn, 165);
    tableView_->setColumnWidth(ContactTableModel::AddressColumn, 175);

    auto* detailsGroup = new QGroupBox("Карточка контакта", splitter);
    auto* detailsLayout = new QVBoxLayout(detailsGroup);
    detailsBrowser_ = new QTextBrowser(detailsGroup);
    detailsBrowser_->setOpenLinks(false);
    detailsLayout->addWidget(detailsBrowser_);

    splitter->addWidget(tableView_);
    splitter->addWidget(detailsGroup);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({840, 320});

    rootLayout->addWidget(splitter, 1);
    setCentralWidget(central);

    countStatusLabel_ = new QLabel(this);
    storageStatusLabel_ = new QLabel("Хранилище: " + storageDescription_, this);
    statusBar()->addWidget(countStatusLabel_, 1);
    statusBar()->addPermanentWidget(storageStatusLabel_);

    connect(addButton_, &QPushButton::clicked, this, [this]() {
        handleAddContact();
    });
    connect(editButton_, &QPushButton::clicked, this, [this]() {
        handleEditContact();
    });
    connect(deleteButton_, &QPushButton::clicked, this, [this]() {
        handleDeleteContact();
    });
    connect(refreshButton_, &QPushButton::clicked, this, [this]() {
        refreshTable();
    });
    connect(resetFiltersButton_, &QPushButton::clicked, this, [this]() {
        resetFilters();
    });

    auto connectFilterEdit = [this](QLineEdit* edit) {
        connect(edit, &QLineEdit::textChanged, this, [this]() {
            applyFilters();
        });
    };
    connectFilterEdit(generalSearchEdit_);
    connectFilterEdit(lastNameFilterEdit_);
    connectFilterEdit(firstNameFilterEdit_);
    connectFilterEdit(middleNameFilterEdit_);
    connectFilterEdit(emailFilterEdit_);
    connectFilterEdit(phoneFilterEdit_);
    connectFilterEdit(addressFilterEdit_);

    connect(phoneTypeFilterCombo_,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            [this]() {
                applyFilters();
            });
    connect(birthDateFilterCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        birthDateFilterEdit_->setEnabled(checked);
        applyFilters();
    });
    connect(birthDateFilterEdit_, &QDateEdit::dateChanged, this, [this]() {
        if (birthDateFilterCheck_->isChecked()) {
            applyFilters();
        }
    });

    connect(tableView_->selectionModel(),
            &QItemSelectionModel::selectionChanged,
            this,
            [this]() {
                updateDetailsPanel();
                updateActionStates();
            });
    connect(tableView_, &QTableView::doubleClicked, this, [this](const QModelIndex&) {
        handleEditContact();
    });

    updateDetailsPanel();
    updateActionStates();
    updateStatusCount();
}

void MainWindow::refreshTable() {
    std::optional<std::uint64_t> previouslySelectedId;
    if (const auto selected = selectedContact(); selected.has_value()) {
        previouslySelectedId = selected->id;
    }

    try {
        std::vector<core::Contact> contacts = service_.getAllContacts();
        tableModel_->setContacts(std::move(contacts));
        if (previouslySelectedId.has_value()) {
            selectContactById(*previouslySelectedId);
        }
    } catch (const std::exception& ex) {
        QMessageBox::critical(this,
                              "Ошибка загрузки контактов",
                              QString::fromUtf8(ex.what()));
    }

    updateDetailsPanel();
    updateActionStates();
    updateStatusCount();
}

void MainWindow::applyFilters() {
    core::ContactSearchCriteria criteria;
    criteria.generalQuery = generalSearchEdit_->text().toStdString();
    criteria.lastName = lastNameFilterEdit_->text().toStdString();
    criteria.firstName = firstNameFilterEdit_->text().toStdString();
    criteria.middleName = middleNameFilterEdit_->text().toStdString();
    criteria.email = emailFilterEdit_->text().toStdString();
    criteria.phone = phoneFilterEdit_->text().toStdString();
    criteria.address = addressFilterEdit_->text().toStdString();

    const int typeData = phoneTypeFilterCombo_->currentData().toInt();
    if (typeData >= 0) {
        criteria.phoneType = static_cast<core::PhoneType>(typeData);
    }

    if (birthDateFilterCheck_->isChecked()) {
        const QDate date = birthDateFilterEdit_->date();
        criteria.birthDate = core::Date{date.day(), date.month(), date.year()};
    }

    proxyModel_->setSearchCriteria(criteria);
    updateDetailsPanel();
    updateActionStates();
    updateStatusCount();
}

void MainWindow::resetFilters() {
    generalSearchEdit_->clear();
    lastNameFilterEdit_->clear();
    firstNameFilterEdit_->clear();
    middleNameFilterEdit_->clear();
    emailFilterEdit_->clear();
    phoneFilterEdit_->clear();
    addressFilterEdit_->clear();
    phoneTypeFilterCombo_->setCurrentIndex(0);
    birthDateFilterCheck_->setChecked(false);
    applyFilters();
}

void MainWindow::updateDetailsPanel() {
    const auto selected = selectedContact();
    if (!selected.has_value()) {
        detailsBrowser_->setHtml(
            "<p style='color: #666666;'>Выберите контакт в таблице для просмотра подробной информации.</p>");
        return;
    }
    detailsBrowser_->setHtml(formatContactHtml(*selected));
}

void MainWindow::updateActionStates() {
    const bool hasSelection = selectedContact().has_value();
    editButton_->setEnabled(hasSelection);
    deleteButton_->setEnabled(hasSelection);
}

void MainWindow::updateStatusCount() {
    const int visibleCount = proxyModel_->rowCount();
    const int totalCount = tableModel_->contactCount();
    countStatusLabel_->setText(
        QString("Контактов: показано %1 из %2").arg(visibleCount).arg(totalCount));
}

std::optional<core::Contact> MainWindow::selectedContact() const {
    if (tableView_->selectionModel() == nullptr) {
        return std::nullopt;
    }
    const QModelIndexList rows = tableView_->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        return std::nullopt;
    }
    const QModelIndex sourceIndex = proxyModel_->mapToSource(rows.front());
    if (!sourceIndex.isValid()) {
        return std::nullopt;
    }
    return tableModel_->contactAt(sourceIndex.row());
}

void MainWindow::selectContactById(std::uint64_t id) {
    const int sourceRow = tableModel_->findRowById(id);
    if (sourceRow < 0) {
        return;
    }
    const QModelIndex sourceIndex = tableModel_->index(sourceRow, 0);
    const QModelIndex proxyIndex = proxyModel_->mapFromSource(sourceIndex);
    if (!proxyIndex.isValid()) {
        return;
    }
    tableView_->selectRow(proxyIndex.row());
    tableView_->scrollTo(proxyIndex);
}

void MainWindow::handleAddContact() {
    ContactDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        std::uint64_t createdId = 0;
        const core::ValidationResult result = service_.addContact(dialog.getContact(), &createdId);
        if (!result.isValid) {
            QMessageBox::warning(this, "Ошибка валидации", formatValidationErrors(result));
            return;
        }
        refreshTable();
        selectContactById(createdId);
    } catch (const std::exception& ex) {
        QMessageBox::critical(this, "Ошибка сохранения", QString::fromUtf8(ex.what()));
    }
}

void MainWindow::handleEditContact() {
    const auto selected = selectedContact();
    if (!selected.has_value()) {
        return;
    }

    ContactDialog dialog(this);
    dialog.setContact(*selected);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        const core::Contact updated = dialog.getContact();
        const core::ValidationResult result = service_.updateContact(updated);
        if (!result.isValid) {
            QMessageBox::warning(this, "Ошибка обновления", formatValidationErrors(result));
            return;
        }
        refreshTable();
        selectContactById(updated.id);
    } catch (const std::exception& ex) {
        QMessageBox::critical(this, "Ошибка сохранения", QString::fromUtf8(ex.what()));
    }
}

void MainWindow::handleDeleteContact() {
    const auto selected = selectedContact();
    if (!selected.has_value()) {
        return;
    }

    const QString question = QString("Удалить контакт \"%1\"?")
                                 .arg(QString::fromStdString(selected->fullName()));
    const auto answer = QMessageBox::question(
        this,
        "Подтверждение удаления",
        question,
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes) {
        return;
    }

    try {
        if (!service_.deleteContact(selected->id)) {
            QMessageBox::warning(this, "Удаление", "Контакт уже отсутствует в хранилище.");
        }
        refreshTable();
    } catch (const std::exception& ex) {
        QMessageBox::critical(this, "Ошибка удаления", QString::fromUtf8(ex.what()));
    }
}

}
