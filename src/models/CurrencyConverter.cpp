#include "CurrencyConverter.h"

#include <QSettings>

QMap<QString, double> CurrencyConverter::s_rates;
bool CurrencyConverter::s_convertSummary = true;
bool CurrencyConverter::s_loaded = false;

void CurrencyConverter::resetDefaults() {
    s_rates["BYN"] = 1.0;
    s_rates["USD"] = 3.25;
    s_rates["EUR"] = 3.50;
    s_rates["RUB"] = 0.034; // 3.40 BYN за 100 RUB
}

void CurrencyConverter::load() {
    resetDefaults();

    QSettings settings("SubscriptionManager", "SubscriptionManager");
    s_rates["USD"] = settings.value("rates/USD", s_rates["USD"]).toDouble();
    s_rates["EUR"] = settings.value("rates/EUR", s_rates["EUR"]).toDouble();
    s_rates["RUB"] = settings.value("rates/RUB", s_rates["RUB"]).toDouble();
    s_convertSummary = settings.value("rates/convert_summary", true).toBool();

    s_loaded = true;
}

void CurrencyConverter::save() {
    QSettings settings("SubscriptionManager", "SubscriptionManager");
    settings.setValue("rates/USD", s_rates["USD"]);
    settings.setValue("rates/EUR", s_rates["EUR"]);
    settings.setValue("rates/RUB", s_rates["RUB"]);
    settings.setValue("rates/convert_summary", s_convertSummary);
}

double CurrencyConverter::rateToByn(const QString& currency) {
    if (!s_loaded) {
        load();
    }
    return s_rates.value(currency, 1.0);
}

void CurrencyConverter::setRateToByn(const QString& currency, double rate) {
    if (!s_loaded) {
        load();
    }
    if (currency != "BYN" && rate > 0.0) {
        s_rates[currency] = rate;
    }
}

double CurrencyConverter::toByn(double amount, const QString& currency) {
    return amount * rateToByn(currency);
}

bool CurrencyConverter::convertSummaryToByn() {
    if (!s_loaded) {
        load();
    }
    return s_convertSummary;
}

void CurrencyConverter::setConvertSummaryToByn(bool enabled) {
    if (!s_loaded) {
        load();
    }
    s_convertSummary = enabled;
    save();
}