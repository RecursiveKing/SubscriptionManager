#include "MainWindow.h"
#include "SubscriptionDialog.h"
#include "AnalyticsWidget.h"
#include "ThemeManager.h"
#include "NotificationBanner.h"
#include "CurrencyRatesDialog.h"
#include "models\CurrencyConverter.h"
#include "ImportStatementDialog.h"
#include "BadgeDelegate.h"

#include <QEasingCurve>
#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QMenu>
#include <QShortcut>
#include <QStyle>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QFile>
#include <QFileDialog>
#include <QMenuBar>
#include <QTextStream>
#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>
#include <QAction>
#include <QKeySequence>

namespace {

constexpr int SortRole = Qt::UserRole + 1;

// Ячейка таблицы с умной сортировкой (по числам и датам вместо строк)
class SortableTableItem : public QTableWidgetItem {
public:
    using QTableWidgetItem::QTableWidgetItem;

    bool operator<(const QTableWidgetItem& other) const override {
        const QVariant a = data(SortRole);
        const QVariant b = other.data(SortRole);
        if (a.isValid() && b.isValid()) {
            if (a.typeId() == QMetaType::Double || b.typeId() == QMetaType::Double) {
                return a.toDouble() < b.toDouble();
            }
            if (a.typeId() == QMetaType::LongLong || b.typeId() == QMetaType::LongLong) {
                return a.toLongLong() < b.toLongLong();
            }
            if (a.typeId() == QMetaType::Int || b.typeId() == QMetaType::Int) {
                return a.toInt() < b.toInt();
            }
        }
        return QTableWidgetItem::operator<(other);
    }
};

// Вспомогательная функция: собирает красивую карточку для верхней панели
QFrame* buildCard(const QString& title,
                  const QString& accent,
                  QLabel*& valueLabel,
                  QWidget* parent)
{
    auto* card = new QFrame(parent);
    card->setObjectName("summaryCard");
    card->setProperty("accent", accent);
    card->setFrameShape(QFrame::StyledPanel);

    auto* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(18);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(15, 23, 42, 28));
    card->setGraphicsEffect(shadow);

    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(4);

    auto* titleLbl = new QLabel(title, card);
    titleLbl->setObjectName("cardTitle");

    valueLabel = new QLabel("—", card);
    valueLabel->setObjectName("cardValue");

    layout->addWidget(titleLbl);
    layout->addWidget(valueLabel);
    return card;
}

// Форматирует суммы по валютам (BYN всегда выводим первым)
QString formatCurrencyTotals(const QMap<QString, double>& totals) {
    if (totals.isEmpty()) {
        return "0.00 BYN";
    }

    QStringList parts;
    if (totals.contains("BYN")) {
        parts << QString("%1 BYN").arg(totals.value("BYN"), 0, 'f', 2);
    }
    for (auto it = totals.cbegin(); it != totals.cend(); ++it) {
        if (it.key() != "BYN") {
            parts << QString("%1 %2").arg(it.value(), 0, 'f', 2).arg(it.key());
        }
    }
    return parts.join(" + ");
}

// Экранирует текст по стандарту CSV (если есть кавычки, точка с запятой или перенос строки)
QString escapeCsv(QString text) {
    text.replace("\"", "\"\"");
    if (text.contains(';') || text.contains('"') || text.contains('\n')) {
        return "\"" + text + "\"";
    }
    return text;
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Менеджер подписок и регулярных платежей");
    setWindowIcon(ThemeManager::createAppIcon());
    resize(1040, 660);

    const QString dbPath = QCoreApplication::applicationDirPath() + "/subscriptions.db";
    if (!m_db.init(dbPath)) {
        QMessageBox::critical(this, "Ошибка базы данных",
                              "Не удалось открыть базу данных:\n" + m_db.lastError());
    }

    CurrencyConverter::load();

    setupUi();

    m_convertToBynAction->setChecked(CurrencyConverter::convertSummaryToByn());

    const Theme savedTheme = ThemeManager::loadTheme();
    ThemeManager::applyTheme(savedTheme);
    m_darkThemeAction->setChecked(savedTheme == Theme::Dark);
    m_analyticsWidget->applyTheme(savedTheme == Theme::Dark);

    reloadAllData();
    QTimer::singleShot(300, this, &MainWindow::showStartupNotifications);
    statusBar()->showMessage("Готово к работе. База данных: " + dbPath);
}

void MainWindow::setupUi() {
    setupMenuBar();

    auto* central = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(14, 14, 14, 10);

    m_notificationBanner = new NotificationBanner(central);
    mainLayout->addWidget(m_notificationBanner);
    
    mainLayout->addWidget(createSummaryBar());

    m_tabs = new QTabWidget(this);
    m_tabs->addTab(createSubscriptionsTab(), "Подписки");
    m_tabs->addTab(createHistoryTab(), "История платежей");

    m_analyticsWidget = new AnalyticsWidget(this);
    m_tabs->addTab(m_analyticsWidget, "Аналитика");

    mainLayout->addWidget(m_tabs, 1);

    setCentralWidget(central);
}

QWidget* MainWindow::createSummaryBar() {
    auto* container = new QWidget(this);
    auto* layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    layout->addWidget(buildCard("Расходы в месяц", "blue", m_monthlyTotalLabel, container), 1);
    layout->addWidget(buildCard("Расходы в год", "emerald", m_yearlyTotalLabel, container), 1);
    layout->addWidget(buildCard("Ближайшее списание", "amber", m_nextPaymentLabel, container), 1);

    return container;
}

QWidget* MainWindow::createSubscriptionsTab() {
    auto* tab = new QWidget(this);
    auto* layout = new QVBoxLayout(tab);
    layout->setSpacing(10);

    // Панель поиска и фильтров
    auto* filterLayout = new QHBoxLayout();

    m_searchEdit = new QLineEdit(tab);
    m_searchEdit->setPlaceholderText("Поиск по названию или заметкам...");
    m_searchEdit->setClearButtonEnabled(true);

    m_categoryFilter = new QComboBox(tab);
    m_categoryFilter->setMinimumWidth(180);
    m_categoryFilter->addItem("Все категории");

    m_onlyActiveCheck = new QCheckBox("Только активные", tab);

    filterLayout->addWidget(m_searchEdit, 1);
    filterLayout->addWidget(new QLabel("Категория:", tab));
    filterLayout->addWidget(m_categoryFilter);
    filterLayout->addWidget(m_onlyActiveCheck);
    layout->addLayout(filterLayout);

    // Таблица подписок
    m_subsTable = new QTableWidget(tab);
    m_subsTable->setColumnCount(7);
    m_subsTable->setHorizontalHeaderLabels({
        "Название", "Категория", "Сумма", "Периодичность",
        "В месяц", "Следующее списание", "Статус"
    });
    m_subsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_subsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_subsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_subsTable->setAlternatingRowColors(true);
    m_subsTable->verticalHeader()->setVisible(false);
    m_subsTable->verticalHeader()->setDefaultSectionSize(38);
    m_subsTable->setItemDelegateForColumn(1, new BadgeDelegate(BadgeDelegate::Mode::Category, m_subsTable));
    m_subsTable->setItemDelegateForColumn(6, new BadgeDelegate(BadgeDelegate::Mode::Status, m_subsTable));
    m_subsTable->setSortingEnabled(true);
    m_subsTable->setContextMenuPolicy(Qt::CustomContextMenu);

    auto* header = m_subsTable->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(6, QHeaderView::ResizeToContents);

    layout->addWidget(m_subsTable, 1);

    // Панель кнопок действий
    auto* btnLayout = new QHBoxLayout();
    m_addBtn = new QPushButton("+ Добавить", tab);
    m_editBtn = new QPushButton("Редактировать", tab);
    m_paidBtn = new QPushButton("Оплачено", tab);
    m_deleteBtn = new QPushButton("Удалить", tab);

    m_addBtn->setObjectName("primaryButton");
    m_paidBtn->setObjectName("successButton");
    m_deleteBtn->setObjectName("dangerButton");
    m_addBtn->setToolTip("Добавить новую подписку (Ctrl+N)");
    m_editBtn->setToolTip("Редактировать выбранную подписку (Ctrl+E)");
    m_deleteBtn->setToolTip("Удалить выбранную подписку (Del)");

    btnLayout->addWidget(m_addBtn);
    btnLayout->addWidget(m_editBtn);
    btnLayout->addWidget(m_paidBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(m_deleteBtn);
    layout->addLayout(btnLayout);

    // Подключение сигналов
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::onAddSubscription);
    connect(m_editBtn, &QPushButton::clicked, this, &MainWindow::onEditSubscription);
    connect(m_paidBtn, &QPushButton::clicked, this, &MainWindow::onMarkAsPaid);
    connect(m_deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteSubscription);

    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::applyFilters);
    connect(m_categoryFilter, &QComboBox::currentIndexChanged, this, &MainWindow::applyFilters);
    connect(m_onlyActiveCheck, &QCheckBox::toggled, this, &MainWindow::applyFilters);

    connect(m_subsTable, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::updateButtonsState);
    connect(m_subsTable, &QTableWidget::cellDoubleClicked,
            this, [this](int, int) { onEditSubscription(); });
    connect(m_subsTable, &QTableWidget::customContextMenuRequested,
        this, &MainWindow::onTableContextMenu);

    auto* addShortcut = new QShortcut(QKeySequence("Ctrl+N"), this);
    connect(addShortcut, &QShortcut::activated,
            this, &MainWindow::onAddSubscription);

    auto* editShortcut = new QShortcut(QKeySequence("Ctrl+E"), m_subsTable);
    editShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(editShortcut, &QShortcut::activated,
            this, &MainWindow::onEditSubscription);

    auto* deleteShortcut = new QShortcut(QKeySequence(Qt::Key_Delete), m_subsTable);
    deleteShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(deleteShortcut, &QShortcut::activated,
            this, &MainWindow::onDeleteSubscription);

    return tab;
}

QWidget* MainWindow::createHistoryTab() {
    auto* tab = new QWidget(this);
    auto* layout = new QVBoxLayout(tab);

    m_historyTable = new QTableWidget(tab);
    m_historyTable->setColumnCount(3);
    m_historyTable->setHorizontalHeaderLabels({"Дата оплаты", "Подписка", "Сумма"});
    m_historyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_historyTable->setAlternatingRowColors(true);
    m_historyTable->verticalHeader()->setVisible(false);
    m_historyTable->verticalHeader()->setDefaultSectionSize(34);
    m_historyTable->setSortingEnabled(true);

    auto* header = m_historyTable->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);

    layout->addWidget(m_historyTable);
    return tab;
}

void MainWindow::reloadAllData() {
    m_subscriptions = m_db.getAllSubscriptions();
    refreshCategoryFilter();
    populateSubscriptionsTable();
    populateHistoryTable();
    updateSummaryCards();
    m_analyticsWidget->updateData(m_subscriptions);
    updateButtonsState();
    if (isVisible()) {
        m_notificationBanner->updateNotifications(m_subscriptions);
    }
}

void MainWindow::refreshCategoryFilter() {
    const QString previous = m_categoryFilter->currentText();

    // QSignalBlocker временно отключает сигналы комбобокса, чтобы не перерисовывать таблицу зря
    QSignalBlocker blocker(m_categoryFilter);
    m_categoryFilter->clear();
    m_categoryFilter->addItem("Все категории");

    QSet<QString> categories;
    for (const auto& sub : m_subscriptions) {
        categories.insert(sub.category);
    }

    QStringList sorted = categories.values();
    sorted.sort(Qt::CaseInsensitive);
    m_categoryFilter->addItems(sorted);

    int idx = m_categoryFilter->findText(previous);
    m_categoryFilter->setCurrentIndex(idx >= 0 ? idx : 0);
}

void MainWindow::populateSubscriptionsTable() {
    const QString search = m_searchEdit->text().trimmed().toLower();
    const QString selectedCategory = m_categoryFilter->currentText();
    const bool filterByCategory = (m_categoryFilter->currentIndex() > 0);
    const bool onlyActive = m_onlyActiveCheck->isChecked();

    m_subsTable->setSortingEnabled(false);
    m_subsTable->setRowCount(0);

    for (const auto& sub : m_subscriptions) {
        if (onlyActive && !sub.active) {
            continue;
        }
        if (filterByCategory && sub.category != selectedCategory) {
            continue;
        }
        if (!search.isEmpty() &&
            !sub.name.toLower().contains(search) &&
            !sub.notes.toLower().contains(search)) {
            continue;
        }

        int row = m_subsTable->rowCount();
        m_subsTable->insertRow(row);

        // 0. Название (прячем ID подписки в Qt::UserRole)
        auto* nameItem = new QTableWidgetItem(sub.name);
        nameItem->setData(Qt::UserRole, sub.id);
        if (!sub.notes.isEmpty()) {
            nameItem->setToolTip("Заметка: " + sub.notes);
        }

        // 1. Категория
        auto* catItem = new QTableWidgetItem(sub.category);

        // 2. Сумма (сортируем по эквиваленту в BYN)
        auto* amountItem = new SortableTableItem(
            QString("%1 %2").arg(sub.amount, 0, 'f', 2).arg(sub.currency));
        amountItem->setData(SortRole, CurrencyConverter::toByn(sub.amount, sub.currency));
        amountItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        // 3. Периодичность
        QString cycleText = (sub.cycle == BillingCycle::CustomDays)
            ? QString("Каждые %1 дн.").arg(sub.customDays)
            : Subscription::cycleToDisplayName(sub.cycle);
        auto* cycleItem = new QTableWidgetItem(cycleText);

        // 4. Стоимость в месяц (сортируем по эквиваленту в BYN)
        auto* monthlyItem = new SortableTableItem(
            QString("%1 %2").arg(sub.monthlyCost(), 0, 'f', 2).arg(sub.currency));
        monthlyItem->setData(SortRole, CurrencyConverter::toByn(sub.monthlyCost(), sub.currency));
        monthlyItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        // 5. Следующее списание и сколько дней осталось
        int daysLeft = sub.daysUntilPayment();
        QString dateText = sub.nextPaymentDate.toString("dd.MM.yyyy");
        if (sub.active) {
            if (daysLeft < 0) {
                dateText += QString(" (просрочено %1 дн.)").arg(-daysLeft);
            } else if (daysLeft == 0) {
                dateText += " (сегодня!)";
            } else if (daysLeft <= 7) {
                dateText += QString(" (через %1 дн.)").arg(daysLeft);
            }
        }
        auto* dateItem = new SortableTableItem(dateText);
        dateItem->setData(SortRole, static_cast<qint64>(sub.nextPaymentDate.toJulianDay()));

        // 6. Статус (активные отдельно от паузы)
        auto* statusItem = new SortableTableItem(sub.active ? "Активна" : "На паузе");
        statusItem->setData(SortRole, sub.active ? 1 : 0);
        statusItem->setTextAlignment(Qt::AlignCenter);

        QList<QTableWidgetItem*> items = {
            nameItem, catItem, amountItem, cycleItem, monthlyItem, dateItem, statusItem
        };

        const bool isDark = (ThemeManager::currentTheme() == Theme::Dark);

        // Цветовая индикация строки
        for (int col = 0; col < items.size(); ++col) {
            if (!sub.active) {
                items[col]->setForeground(isDark ? QColor("#64748b") : QColor("#94a3b8"));
            } else if (daysLeft < 0) {
                items[col]->setBackground(isDark ? QColor("#4c1d24") : QColor("#ffe4e6"));
                items[col]->setForeground(isDark ? QColor("#fecdd3") : QColor("#9f1239"));
            } else if (daysLeft <= 3) {
                items[col]->setBackground(isDark ? QColor("#452c0e") : QColor("#fef3c7"));
                items[col]->setForeground(isDark ? QColor("#fde68a") : QColor("#92400e"));
            }
            m_subsTable->setItem(row, col, items[col]);
        }
    }
    m_subsTable->setSortingEnabled(true);
}

void MainWindow::populateHistoryTable() {
    const auto history = m_db.getPaymentHistory();
    m_historyTable->setSortingEnabled(false);
    m_historyTable->setRowCount(0);

    for (const auto& rec : history) {
        int row = m_historyTable->rowCount();
        m_historyTable->insertRow(row);

        auto* dateItem = new SortableTableItem(rec.paidDate.toString("dd.MM.yyyy"));
        dateItem->setData(SortRole, static_cast<qint64>(rec.paidDate.toJulianDay()));

        auto* nameItem = new QTableWidgetItem(rec.subscriptionName);

        auto* amountItem = new SortableTableItem(
            QString("%1 %2").arg(rec.amount, 0, 'f', 2).arg(rec.currency));
        amountItem->setData(SortRole, CurrencyConverter::toByn(rec.amount, rec.currency));
        amountItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_historyTable->setItem(row, 0, dateItem);
        m_historyTable->setItem(row, 1, nameItem);
        m_historyTable->setItem(row, 2, amountItem);
    }

    m_historyTable->setSortingEnabled(true);
}

void MainWindow::updateSummaryCards() {
    QMap<QString, double> monthlyTotals;
    QMap<QString, double> yearlyTotals;
    double monthlyByn = 0.0;
    double yearlyByn = 0.0;
    bool hasForeignCurrency = false;

    const Subscription* nearest = nullptr;

    for (const auto& sub : m_subscriptions) {
        if (!sub.active) {
            continue;
        }
        const double mCost = sub.monthlyCost();
        const double yCost = sub.yearlyCost();

        monthlyTotals[sub.currency] += mCost;
        yearlyTotals[sub.currency] += yCost;

        monthlyByn += CurrencyConverter::toByn(mCost, sub.currency);
        yearlyByn += CurrencyConverter::toByn(yCost, sub.currency);

        if (sub.currency != "BYN") {
            hasForeignCurrency = true;
        }

        if (nearest == nullptr || sub.nextPaymentDate < nearest->nextPaymentDate) {
            nearest = &sub;
        }
    }

    const QString exactMonthly = formatCurrencyTotals(monthlyTotals);
    const QString exactYearly = formatCurrencyTotals(yearlyTotals);

    if (CurrencyConverter::convertSummaryToByn()) {
        const QString prefix = hasForeignCurrency ? "≈ " : "";

        auto animateLabel = [this, prefix](QVariantAnimation*& anim,
                                    double& currentVal,
                                    double targetVal,
                                    QLabel* label) {
            if (!anim) {
                anim = new QVariantAnimation(this);
                anim->setDuration(320);
                anim->setEasingCurve(QEasingCurve::OutCubic);
            }
            anim->stop();
            anim->disconnect();

            if (qAbs(currentVal - targetVal) < 0.005) {
                currentVal = targetVal;
                label->setText(QString("%1%2 BYN").arg(prefix).arg(currentVal, 0, 'f', 2));
                return;
            }

            connect(anim, &QVariantAnimation::valueChanged, this,
                    [label, prefix, &currentVal](const QVariant& val) {
                    currentVal = val.toDouble();
                    label->setText(QString("%1%2 BYN").arg(prefix).arg(currentVal, 0, 'f', 2));
                });

            anim->setStartValue(currentVal);
            anim->setEndValue(targetVal);
            anim->start();
        };

        animateLabel(m_monthlyAnim, m_displayedMonthlyByn, monthlyByn, m_monthlyTotalLabel);
        animateLabel(m_yearlyAnim, m_displayedYearlyByn, yearlyByn, m_yearlyTotalLabel);

        m_monthlyTotalLabel->setToolTip(
            hasForeignCurrency ? "По валютам: " + exactMonthly : "");
        m_yearlyTotalLabel->setToolTip(
            hasForeignCurrency ? "По валютам: " + exactYearly : "");
    } else {
        if (m_monthlyAnim) m_monthlyAnim->stop();
        if (m_yearlyAnim) m_yearlyAnim->stop();
        m_displayedMonthlyByn = monthlyByn;
        m_displayedYearlyByn = yearlyByn;

        m_monthlyTotalLabel->setText(exactMonthly);
        m_yearlyTotalLabel->setText(exactYearly);
        m_monthlyTotalLabel->setToolTip("");
        m_yearlyTotalLabel->setToolTip("");
    }

    if (nearest != nullptr) {
        m_nextPaymentLabel->setText(
            QString("%1 — %2")
                .arg(nearest->name, nearest->nextPaymentDate.toString("dd.MM.yyyy")));
    } else {
        m_nextPaymentLabel->setText("Нет активных");
    }
}

int MainWindow::selectedSubscriptionId() const {
    int row = m_subsTable->currentRow();
    if (row < 0) {
        return -1;
    }
    auto* item = m_subsTable->item(row, 0);
    return item ? item->data(Qt::UserRole).toInt() : -1;
}

const Subscription* MainWindow::findSubscriptionById(int id) const {
    for (const auto& sub : m_subscriptions) {
        if (sub.id == id) {
            return &sub;
        }
    }
    return nullptr;
}

void MainWindow::updateButtonsState() {
    const Subscription* selected = findSubscriptionById(selectedSubscriptionId());
    bool hasSelection = (selected != nullptr);

    m_editBtn->setEnabled(hasSelection);
    m_deleteBtn->setEnabled(hasSelection);
    m_paidBtn->setEnabled(hasSelection && selected->active);
}

void MainWindow::applyFilters() {
    populateSubscriptionsTable();
    updateButtonsState();
}

void MainWindow::onAddSubscription() {
    SubscriptionDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        Subscription sub = dialog.subscription();
        if (m_db.addSubscription(sub)) {
            reloadAllData();
            statusBar()->showMessage("Добавлена подписка: " + sub.name, 4000);
        } else {
            QMessageBox::critical(this, "Ошибка сохранения", m_db.lastError());
        }
    }
}

void MainWindow::onEditSubscription() {
    const Subscription* existing = findSubscriptionById(selectedSubscriptionId());
    if (!existing) {
        return;
    }

    SubscriptionDialog dialog(this, existing);
    if (dialog.exec() == QDialog::Accepted) {
        Subscription updated = dialog.subscription();
        if (m_db.updateSubscription(updated)) {
            reloadAllData();
            statusBar()->showMessage("Подписка обновлена: " + updated.name, 4000);
        } else {
            QMessageBox::critical(this, "Ошибка обновления", m_db.lastError());
        }
    }
}

void MainWindow::onDeleteSubscription() {
    const Subscription* existing = findSubscriptionById(selectedSubscriptionId());
    if (!existing) {
        return;
    }

    auto reply = QMessageBox::question(
        this,
        "Удаление подписки",
        QString("Удалить подписку «%1» и всю её историю платежей?").arg(existing->name),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        const QString deletedName = existing->name;
        if (m_db.deleteSubscription(existing->id)) {
            reloadAllData();
            statusBar()->showMessage("Подписка удалена: " + deletedName, 4000);
        } else {
            QMessageBox::critical(this, "Ошибка удаления", m_db.lastError());
        }
    }
}

void MainWindow::onMarkAsPaid() {
    const Subscription* existing = findSubscriptionById(selectedSubscriptionId());
    if (!existing) {
        return;
    }

    Subscription subCopy = *existing;
    if (m_db.markAsPaid(subCopy)) {
        reloadAllData();
        statusBar()->showMessage(
            QString("Оплата «%1» записана. Следующее списание: %2")
                .arg(subCopy.name, subCopy.nextPaymentDate.toString("dd.MM.yyyy")),
            5000);
    } else {
        QMessageBox::critical(this, "Ошибка записи платежа", m_db.lastError());
    }
}

void MainWindow::setupMenuBar() {
    auto* fileMenu = menuBar()->addMenu("Файл");

    auto* importAction = fileMenu->addAction("Импорт выписки из CSV...");
    fileMenu->addSeparator();
    auto* exportSubsAction = fileMenu->addAction("Экспорт подписок в CSV...");
    auto* exportHistoryAction = fileMenu->addAction("Экспорт истории платежей в CSV...");
    fileMenu->addSeparator();
    auto* exitAction = fileMenu->addAction("Выход");

    connect(importAction, &QAction::triggered,
            this, &MainWindow::onImportBankStatementCsv);
    connect(exportSubsAction, &QAction::triggered,
            this, &MainWindow::onExportSubscriptionsCsv);
    connect(exportHistoryAction, &QAction::triggered,
            this, &MainWindow::onExportHistoryCsv);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    auto* viewMenu = menuBar()->addMenu("Вид");
    m_darkThemeAction = viewMenu->addAction("Тёмная тема");
    m_darkThemeAction->setCheckable(true);
    m_darkThemeAction->setShortcut(QKeySequence("Ctrl+T"));

    connect(m_darkThemeAction, &QAction::triggered,
            this, &MainWindow::onToggleTheme);

    auto* settingsMenu = menuBar()->addMenu("Настройки");
    auto* ratesAction = settingsMenu->addAction("Курсы валют...");
    m_convertToBynAction = settingsMenu->addAction("Сводить итоги в BYN");
    m_convertToBynAction->setCheckable(true);

    connect(ratesAction, &QAction::triggered,
            this, &MainWindow::onEditCurrencyRates);
    connect(m_convertToBynAction, &QAction::triggered,
            this, &MainWindow::onToggleConvertToByn);
}

void MainWindow::onExportSubscriptionsCsv() {
    const QString filePath = QFileDialog::getSaveFileName(
        this,
        "Сохранить список подписок",
        "subscriptions_export.csv",
        "CSV файлы (*.csv)");

    if (filePath.isEmpty()) {
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Ошибка экспорта",
                              "Не удалось открыть файл для записи:\n" + file.errorString());
        return;
    }

    QTextStream out(&file);
    out.setGenerateByteOrderMark(true); // UTF-8 BOM для корректной кириллицы в Excel

    out << "Название;Категория;Сумма;Валюта;Периодичность;В месяц;Следующее списание;Статус;Заметки\n";
    for (const auto& sub : m_subscriptions) {
        QString cycleText = (sub.cycle == BillingCycle::CustomDays)
            ? QString("Каждые %1 дн.").arg(sub.customDays)
            : Subscription::cycleToDisplayName(sub.cycle);

        out << escapeCsv(sub.name) << ';'
            << escapeCsv(sub.category) << ';'
            << QString::number(sub.amount, 'f', 2) << ';'
            << escapeCsv(sub.currency) << ';'
            << escapeCsv(cycleText) << ';'
            << QString::number(sub.monthlyCost(), 'f', 2) << ';'
            << sub.nextPaymentDate.toString("dd.MM.yyyy") << ';'
            << (sub.active ? "Активна" : "На паузе") << ';'
            << escapeCsv(sub.notes) << '\n';
    }

    statusBar()->showMessage("Список подписок экспортирован в " + filePath, 5000);
}

void MainWindow::onExportHistoryCsv() {
    const auto history = m_db.getPaymentHistory();
    if (history.isEmpty()) {
        QMessageBox::information(this, "Экспорт истории", "История платежей пока пуста.");
        return;
    }

    const QString filePath = QFileDialog::getSaveFileName(
        this,
        "Сохранить историю платежей",
        "payment_history.csv",
        "CSV файлы (*.csv)");

    if (filePath.isEmpty()) {
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "Ошибка экспорта",
                              "Не удалось открыть файл для записи:\n" + file.errorString());
        return;
    }

    QTextStream out(&file);
    out.setGenerateByteOrderMark(true);

    out << "Дата оплаты;Подписка;Сумма;Валюта\n";
    for (const auto& rec : history) {
        out << rec.paidDate.toString("dd.MM.yyyy") << ';'
            << escapeCsv(rec.subscriptionName) << ';'
            << QString::number(rec.amount, 'f', 2) << ';'
            << escapeCsv(rec.currency) << '\n';
    }

    statusBar()->showMessage("История платежей экспортирована в " + filePath, 5000);
}

void MainWindow::onToggleTheme(bool dark) {
    ThemeManager::applyTheme(dark ? Theme::Dark : Theme::Light);
    m_analyticsWidget->applyTheme(dark);
    populateSubscriptionsTable();
}

void MainWindow::showStartupNotifications() {
    if (QSystemTrayIcon::isSystemTrayAvailable() && !m_trayIcon) {
        m_trayIcon = new QSystemTrayIcon(this);
        m_trayIcon->setIcon(ThemeManager::createAppIcon());
        m_trayIcon->setToolTip("Менеджер подписок и регулярных платежей");
        m_trayIcon->show();
    }

    const QString message = m_notificationBanner->updateNotifications(m_subscriptions);
    if (message.isEmpty() || !m_trayIcon) {
        return;
    }

    QTimer::singleShot(1000, this, [this, message]() {
        if (m_trayIcon && m_trayIcon->isVisible()) {
            m_trayIcon->showMessage(
                "Напоминание о подписках",
                message,
                QSystemTrayIcon::Information,
                6000
            );
        }
    });
}

void MainWindow::onEditCurrencyRates() {
    CurrencyRatesDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        updateSummaryCards();
        m_analyticsWidget->updateData(m_subscriptions);
        statusBar()->showMessage("Курсы валют обновлены", 4000);
    }
}

void MainWindow::onToggleConvertToByn(bool enabled) {
    CurrencyConverter::setConvertSummaryToByn(enabled);
    updateSummaryCards();
}

void MainWindow::onToggleActive() {
    const Subscription* existing = findSubscriptionById(selectedSubscriptionId());
    if (!existing) {
        return;
    }

    Subscription updated = *existing;
    updated.active = !updated.active;

    if (m_db.updateSubscription(updated)) {
        reloadAllData();
        statusBar()->showMessage(
            updated.active
                ? QString("Подписка «%1» возобновлена").arg(updated.name)
                : QString("Подписка «%1» поставлена на паузу").arg(updated.name),
            4000);
    } else {
        QMessageBox::critical(this, "Ошибка обновления", m_db.lastError());
    }
}

void MainWindow::onTableContextMenu(const QPoint& pos) {
    QTableWidgetItem* clickedItem = m_subsTable->itemAt(pos);
    if (!clickedItem) {
        return;
    }

    m_subsTable->selectRow(clickedItem->row());
    const Subscription* sub = findSubscriptionById(selectedSubscriptionId());
    if (!sub) {
        return;
    }

    QMenu menu(this);

    auto* paidAction = menu.addAction("Отметить как оплаченное");
    paidAction->setEnabled(sub->active);
    connect(paidAction, &QAction::triggered, this, &MainWindow::onMarkAsPaid);

    auto* editAction = menu.addAction("Редактировать\tCtrl+E");
    connect(editAction, &QAction::triggered, this, &MainWindow::onEditSubscription);

    auto* toggleAction = menu.addAction(
        sub->active ? "Поставить на паузу" : "Возобновить подписку");
    connect(toggleAction, &QAction::triggered, this, &MainWindow::onToggleActive);

    menu.addSeparator();

    auto* deleteAction = menu.addAction("Удалить\tDel");
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteSubscription);

    // Координаты pos приходят относительно viewport таблицы, переводим их в экранные
    menu.exec(m_subsTable->viewport()->mapToGlobal(pos));
}

void MainWindow::onImportBankStatementCsv() {
    ImportStatementDialog dialog(m_subscriptions, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const auto toAdd = dialog.selectedSubscriptions();
    int addedCount = 0;
    for (Subscription sub : toAdd) {
        if (m_db.addSubscription(sub)) {
            ++addedCount;
        }
    }

    if (addedCount > 0) {
        reloadAllData();
        statusBar()->showMessage(
            QString("Импортировано подписок из выписки: %1").arg(addedCount),
            5000);
    }
}