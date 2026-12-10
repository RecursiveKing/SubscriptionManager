#pragma once

#include <QDialog>
#include <QVector>

#include "models/StatementImporter.h"

class QLabel;
class QPushButton;
class QTableWidget;

class ImportStatementDialog : public QDialog {
    Q_OBJECT

public:
    explicit ImportStatementDialog(const QVector<Subscription>& existingSubscriptions,
                                   QWidget* parent = nullptr);

    QVector<Subscription> selectedSubscriptions() const;

private slots:
    void onChooseFile();
    void onCreateSampleFile();
    void updateImportButtonState();

private:
    void loadCsvFile(const QString& filePath);
    void populateTable();

    QVector<Subscription> m_existingSubscriptions;
    QVector<DetectedSubscription> m_detected;

    QLabel* m_statusLabel = nullptr;
    QTableWidget* m_table = nullptr;
    QPushButton* m_importBtn = nullptr;
};