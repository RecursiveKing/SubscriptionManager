#include "ImportStatementDialog.h"

#include <QAbstractItemView>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ImportStatementDialog::ImportStatementDialog(
    const QVector<Subscription>& existingSubscriptions,
    QWidget* parent)
    : QDialog(parent)
    , m_existingSubscriptions(existingSubscriptions)
{
    setWindowTitle("Импорт банковской выписки (CSV)");
    resize(860, 480);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    // Верхняя панель с кнопками загрузки
    auto* topBar = new QHBoxLayout();
    auto* openBtn = new QPushButton("Выбрать CSV-файл...", this);
    openBtn->setObjectName("primaryButton");

    auto* sampleBtn = new QPushButton("Создать тестовую выписку...", this);

    topBar->addWidget(openBtn);
    topBar->addWidget(sampleBtn);
    topBar->addStretch();
    mainLayout->addLayout(topBar);

    m_statusLabel = new QLabel(
        "Выберите CSV-выписку из банка (столбцы: Дата, Описание, Сумма, Валюта). "
        "Алгоритм найдёт повторяющиеся списания с похожей суммой и регулярным интервалом.",
        this);
    m_statusLabel->setWordWrap(true);
    mainLayout->addWidget(m_statusLabel);

    // Таблица найденных подписок
    m_table = new QTableWidget(this);
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({
        "Сервис", "Категория", "Сумма", "Периодичность",
        "Найдено", "Следующее списание", "Статус"
    });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->verticalHeader()->setVisible(false);

    auto* header = m_table->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(6, QHeaderView::ResizeToContents);

    mainLayout->addWidget(m_table, 1);

    // Нижние кнопки
    auto* bottomBar = new QHBoxLayout();
    bottomBar->addStretch();

    m_importBtn = new QPushButton("Добавить выбранные", this);
    m_importBtn->setObjectName("successButton");
    m_importBtn->setEnabled(false);

    auto* cancelBtn = new QPushButton("Отмена", this);

    bottomBar->addWidget(m_importBtn);
    bottomBar->addWidget(cancelBtn);
    mainLayout->addLayout(bottomBar);

    connect(openBtn, &QPushButton::clicked, this, &ImportStatementDialog::onChooseFile);
    connect(sampleBtn, &QPushButton::clicked, this, &ImportStatementDialog::onCreateSampleFile);
    connect(m_table, &QTableWidget::itemChanged,
            this, &ImportStatementDialog::updateImportButtonState);
    connect(m_importBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void ImportStatementDialog::onChooseFile() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Выберите CSV-выписку",
        "",
        "CSV файлы (*.csv);;Все файлы (*.*)");

    if (!path.isEmpty()) {
        loadCsvFile(path);
    }
}

void ImportStatementDialog::onCreateSampleFile() {
    const QString path = QFileDialog::getSaveFileName(
        this,
        "Сохранить тестовую выписку",
        "sample_bank_statement.csv",
        "CSV файлы (*.csv)");

    if (path.isEmpty()) {
        return;
    }

    QString err;
    if (!StatementImporter::createSampleCsv(path, &err)) {
        QMessageBox::critical(this, "Ошибка", err);
        return;
    }

    // Сразу загружаем только что созданный тестовый файл
    loadCsvFile(path);
}

void ImportStatementDialog::loadCsvFile(const QString& filePath) {
    QString err;
    const auto transactions = StatementImporter::parseCsvFile(filePath, &err);
    if (transactions.isEmpty()) {
        QMessageBox::warning(this, "Импорт выписки", err);
        return;
    }

    m_detected = StatementImporter::detectRecurring(transactions, m_existingSubscriptions);
    populateTable();

    if (m_detected.isEmpty()) {
        m_statusLabel->setText(
            QString("Проанализировано операций: %1. Регулярных подписок не обнаружено.")
                .arg(transactions.size()));
    } else {
        m_statusLabel->setText(
            QString("Проанализировано операций: %1. Найдено регулярных списаний: %2. "
                    "Отметьте нужные галочками и нажмите «Добавить выбранные».")
                .arg(transactions.size())
                .arg(m_detected.size()));
    }
}

void ImportStatementDialog::populateTable() {
    m_table->blockSignals(true);
    m_table->setRowCount(0);

    for (int i = 0; i < m_detected.size(); ++i) {
        const auto& item = m_detected[i];
        const auto& sub = item.subscription;

        const int row = m_table->rowCount();
        m_table->insertRow(row);

        auto* nameItem = new QTableWidgetItem(sub.name);
        nameItem->setFlags(nameItem->flags() | Qt::ItemIsUserCheckable);
        nameItem->setCheckState(item.alreadyExists ? Qt::Unchecked : Qt::Checked);

        auto* catItem = new QTableWidgetItem(sub.category);

        auto* amountItem = new QTableWidgetItem(
            QString("%1 %2").arg(sub.amount, 0, 'f', 2).arg(sub.currency));
        amountItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        const QString cycleText = (sub.cycle == BillingCycle::CustomDays)
            ? QString("Каждые %1 дн.").arg(sub.customDays)
            : QString("%1 (~%2 дн.)")
                  .arg(Subscription::cycleToDisplayName(sub.cycle))
                  .arg(item.avgIntervalDays);
        auto* cycleItem = new QTableWidgetItem(cycleText);

        auto* countItem = new QTableWidgetItem(QString("%1 раз(а)").arg(item.occurrences));
        countItem->setTextAlignment(Qt::AlignCenter);

        auto* nextDateItem = new QTableWidgetItem(sub.nextPaymentDate.toString("dd.MM.yyyy"));
        nextDateItem->setTextAlignment(Qt::AlignCenter);

        auto* statusItem = new QTableWidgetItem(
            item.alreadyExists ? "Уже есть в списке" : "Новая");
        statusItem->setTextAlignment(Qt::AlignCenter);

        m_table->setItem(row, 0, nameItem);
        m_table->setItem(row, 1, catItem);
        m_table->setItem(row, 2, amountItem);
        m_table->setItem(row, 3, cycleItem);
        m_table->setItem(row, 4, countItem);
        m_table->setItem(row, 5, nextDateItem);
        m_table->setItem(row, 6, statusItem);
    }

    m_table->blockSignals(false);
    updateImportButtonState();
}

void ImportStatementDialog::updateImportButtonState() {
    int checkedCount = 0;
    for (int row = 0; row < m_table->rowCount(); ++row) {
        auto* item = m_table->item(row, 0);
        if (item && item->checkState() == Qt::Checked) {
            ++checkedCount;
        }
    }

    m_importBtn->setEnabled(checkedCount > 0);
    m_importBtn->setText(checkedCount > 0
        ? QString("Добавить выбранные (%1)").arg(checkedCount)
        : "Добавить выбранные");
}

QVector<Subscription> ImportStatementDialog::selectedSubscriptions() const {
    QVector<Subscription> result;
    for (int row = 0; row < m_table->rowCount() && row < m_detected.size(); ++row) {
        auto* item = m_table->item(row, 0);
        if (item && item->checkState() == Qt::Checked) {
            result.push_back(m_detected[row].subscription);
        }
    }
    return result;
}