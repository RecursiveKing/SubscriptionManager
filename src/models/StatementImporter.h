#pragma once

#include <QDate>
#include <QString>
#include <QVector>

#include "Subscription.h"

struct BankTransaction {
    QDate date;
    QString merchant;
    double amount = 0.0; // Положительное значение расхода
    QString currency = "BYN";
};

struct DetectedSubscription {
    Subscription subscription;
    int occurrences = 0;
    int avgIntervalDays = 0;
    QDate lastChargeDate;
    bool alreadyExists = false;
};

class StatementImporter {
public:
    static QVector<BankTransaction> parseCsvFile(const QString& filePath,
                                                 QString* errorOut = nullptr);

    static QVector<DetectedSubscription> detectRecurring(
        const QVector<BankTransaction>& transactions,
        const QVector<Subscription>& existingSubscriptions);

    static bool createSampleCsv(const QString& filePath,
                                QString* errorOut = nullptr);
};