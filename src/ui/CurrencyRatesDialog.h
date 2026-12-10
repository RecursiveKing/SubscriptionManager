#pragma once

#include <QDialog>

class QDoubleSpinBox;

class CurrencyRatesDialog : public QDialog {
    Q_OBJECT;

public:
    explicit CurrencyRatesDialog(QWidget* parent = nullptr);

private slots:
    void onRestoreDefaults();
    void onAccept();

private:
    void loadCurrentRates();

    QDoubleSpinBox* m_usdSpin = nullptr;
    QDoubleSpinBox* m_eurSpin = nullptr;
    QDoubleSpinBox* m_rub100Spin = nullptr; // была ошибка с m_rubSpin
};