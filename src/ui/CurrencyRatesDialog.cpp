#include "CurrencyRatesDialog.h"
#include "models/CurrencyConverter.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

CurrencyRatesDialog::CurrencyRatesDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Курсы валют к BYN");
    setMinimumWidth(360);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);

    auto* hintLabel = new QLabel(
        "Укажите актуальные курсы для пересчёта зарубежных подписок в белорусские рубли:",
        this);
    hintLabel->setWordWrap(true);
    mainLayout->addWidget(hintLabel);

    auto* formLayout = new QFormLayout();

    auto createRateSpin = [this]() {
        auto* spin = new QDoubleSpinBox(this);
        spin->setRange(0.01, 1000.0);
        spin->setDecimals(4);
        spin->setSingleStep(0.05);
        spin->setSuffix(" BYN");
        return spin;
    };

    m_usdSpin = createRateSpin();
    m_eurSpin = createRateSpin();
    m_rub100Spin = createRateSpin();

    formLayout->addRow("1 USD =", m_usdSpin);
    formLayout->addRow("1 EUR =", m_eurSpin);
    formLayout->addRow("100 RUB =", m_rub100Spin);

    mainLayout->addLayout(formLayout);

    auto* buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::RestoreDefaults,
        this);
    buttonBox->button(QDialogButtonBox::Ok)->setText("Сохранить");
    buttonBox->button(QDialogButtonBox::Cancel)->setText("Отмена");
    buttonBox->button(QDialogButtonBox::RestoreDefaults)->setText("По умолчанию");

    mainLayout->addWidget(buttonBox);

    connect(buttonBox->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked,
            this, &CurrencyRatesDialog::onRestoreDefaults);
    connect(buttonBox, &QDialogButtonBox::accepted,
            this, &CurrencyRatesDialog::onAccept);
    connect(buttonBox, &QDialogButtonBox::rejected,
            this, &QDialog::reject);

    loadCurrentRates();
}

void CurrencyRatesDialog::loadCurrentRates() {
    m_usdSpin->setValue(CurrencyConverter::rateToByn("USD"));
    m_eurSpin->setValue(CurrencyConverter::rateToByn("EUR"));
    m_rub100Spin->setValue(CurrencyConverter::rateToByn("RUB") * 100.0);
}

void CurrencyRatesDialog::onRestoreDefaults() {
    m_usdSpin->setValue(3.25);
    m_eurSpin->setValue(3.50);
    m_rub100Spin->setValue(3.40);
}

void CurrencyRatesDialog::onAccept() {
    CurrencyConverter::setRateToByn("USD", m_usdSpin->value());
    CurrencyConverter::setRateToByn("EUR", m_eurSpin->value());
    CurrencyConverter::setRateToByn("RUB", m_rub100Spin->value() / 100.0);
    CurrencyConverter::save();
    accept();
}