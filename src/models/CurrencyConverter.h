#pragma once

#include <QMap>
#include <QString>

class CurrencyConverter {
public:
    static void load();
    static void save();
    static void resetDefaults();

    // Возвращает курс за 1 единицу валюты в BYN
    static double rateToByn(const QString& currency);
    static void setRateToByn(const QString& currency, double rate);

    // Переводит сумму из указанной валюты в BYN
    static double toByn(double amount, const QString& currency);

    // Настройка: сводить ли карточки сводки к единому итогу в BYN
    static bool convertSummaryToByn();
    static void setConvertSummaryToByn(bool enabled);

private:
    static QMap<QString, double> s_rates;
    static bool s_convertSummary;
    static bool s_loaded;
};