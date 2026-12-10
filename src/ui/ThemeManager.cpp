#include "ThemeManager.h"

#include <QApplication>
#include <QSettings>
#include <QColor>
#include <QPalette>
#include <QLinearGradient>
#include <QPainter>
#include <Qpen>
#include <QPixmap>

namespace {

QPalette createLightPalette() {
    QPalette p;
    p.setColor(QPalette::Window, QColor("#f3f5f9"));
    p.setColor(QPalette::WindowText, QColor("#1e293b"));
    p.setColor(QPalette::Base, QColor("#ffffff"));
    p.setColor(QPalette::AlternateBase, QColor("#f1f5f9"));
    p.setColor(QPalette::ToolTipBase, QColor("#ffffff"));
    p.setColor(QPalette::ToolTipText, QColor("#1e293b"));
    p.setColor(QPalette::Text, QColor("#1e293b"));
    p.setColor(QPalette::Button, QColor("#ffffff"));
    p.setColor(QPalette::ButtonText, QColor("#1e293b"));
    p.setColor(QPalette::BrightText, QColor("#ffffff"));
    p.setColor(QPalette::Highlight, QColor("#2563eb"));
    p.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    p.setColor(QPalette::PlaceholderText, QColor("#94a3b8"));
    return p;
}

QPalette createDarkPalette() {
    QPalette p;
    p.setColor(QPalette::Window, QColor("#0f172a"));
    p.setColor(QPalette::WindowText, QColor("#e2e8f0"));
    p.setColor(QPalette::Base, QColor("#0f172a"));
    p.setColor(QPalette::AlternateBase, QColor("#1e293b"));
    p.setColor(QPalette::ToolTipBase, QColor("#1e293b"));
    p.setColor(QPalette::ToolTipText, QColor("#f8fafc"));
    p.setColor(QPalette::Text, QColor("#f8fafc"));
    p.setColor(QPalette::Button, QColor("#334155"));
    p.setColor(QPalette::ButtonText, QColor("#f8fafc"));
    p.setColor(QPalette::BrightText, QColor("#ffffff"));
    p.setColor(QPalette::Highlight, QColor("#3b82f6"));
    p.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    p.setColor(QPalette::PlaceholderText, QColor("#64748b"));
    return p;
}

} // namespace

Theme ThemeManager::s_currentTheme = Theme::Light;

Theme ThemeManager::loadTheme() {
    QSettings settings("SubscriptionManager", "SubscriptionManager");
    const QString value = settings.value("ui/theme", "light").toString();
    return (value == "dark") ? Theme::Dark : Theme::Light;
}

void ThemeManager::saveTheme(Theme theme) {
    QSettings settings("SubscriptionManager", "SubscriptionManager");
    settings.setValue("ui/theme", theme == Theme::Dark ? "dark" : "light");
}

void ThemeManager::applyTheme(Theme theme) {
    s_currentTheme = theme;
    qApp->setPalette(theme == Theme::Dark ? createDarkPalette() : createLightPalette());
    qApp->setStyleSheet(theme == Theme::Dark ? darkStyleSheet() : lightStyleSheet());
    saveTheme(theme);
}

Theme ThemeManager::currentTheme() {
    return s_currentTheme;
}

QIcon ThemeManager::createAppIcon() {
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);

    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Градиентная скруглённая подложка
    QLinearGradient grad(0, 0, 64, 64);
    grad.setColorAt(0.0, QColor("#3b82f6"));
    grad.setColorAt(1.0, QColor("#6366f1"));

    p.setPen(Qt::NoPen);
    p.setBrush(grad);
    p.drawRoundedRect(4, 4, 56, 56, 14, 14);

    // Стилизованная банковская карта / регулярный платёж
    p.setPen(QPen(Qt::white, 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(15, 21, 34, 22, 4, 4);
    p.drawLine(15, 29, 49, 29);

    // Небольшой яркий маркер-индикатор в углу карты
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#34d399"));
    p.drawEllipse(QPointF(42, 37), 3.2, 3.2);

    return QIcon(pixmap);
}

QString ThemeManager::lightStyleSheet() {
    return R"(
        QMainWindow, QDialog {
            background-color: #f3f5f9;
            color: #1e293b;
            font-family: "Segoe UI", Arial, sans-serif;
            font-size: 13px;
        }

        QWidget {
            color: #1e293b;
        }

        /* Карточки сводки */
        QFrame#summaryCard {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 10px;
            padding: 8px;
        }
        QFrame#summaryCard[accent="blue"] {
            border-left: 4px solid #3b82f6;
        }
        QFrame#summaryCard[accent="emerald"] {
            border-left: 4px solid #10b981;
        }
        QFrame#summaryCard[accent="amber"] {
            border-left: 4px solid #f59e0b;
        }
        QLabel#cardTitle {
            color: #64748b;
            font-size: 12px;
            font-weight: 500;
            border: none;
            background: transparent;
        }
        QLabel#cardValue {
            color: #0f172a;
            font-size: 19px;
            font-weight: 700;
            border: none;
            background: transparent;
        }
        QLabel#analyticsTotal {
            color: #0f172a;
            font-size: 14px;
            font-weight: 600;
        }

        /* Вкладки */
        QTabWidget::pane {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 10px;
            padding: 8px;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #e2e8f0;
            color: #475569;
            padding: 8px 18px;
            margin-right: 4px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #ffffff;
            color: #2563eb;
            border: 1px solid #e2e8f0;
            border-bottom: 2px solid #2563eb;
        }
        QTabBar::tab:hover:!selected {
            background-color: #cbd5e1;
        }

        /* Таблицы */
        QTableWidget {
            background-color: #ffffff;
            alternate-background-color: #f8fafc;
            gridline-color: #e2e8f0;
            border: 1px solid #e2e8f0;
            border-radius: 8px;
            selection-background-color: #dbeafe;
            selection-color: #1e3a8a;
        }
        QTableWidget::item {
            padding: 6px 8px;
        }
        QHeaderView::section {
            background-color: #f1f5f9;
            color: #334155;
            padding: 8px;
            border: none;
            border-bottom: 1px solid #cbd5e1;
            font-weight: 600;
        }

        /* Поля ввода */
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit, QTextEdit {
            background-color: #ffffff;
            color: #1e293b;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 6px 10px;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus,
        QDoubleSpinBox:focus, QDateEdit:focus, QTextEdit:focus {
            border: 1px solid #2563eb;
        }
        QComboBox QAbstractItemView {
            background-color: #ffffff;
            color: #1e293b;
            selection-background-color: #dbeafe;
            selection-color: #1e3a8a;
            border: 1px solid #cbd5e1;
            outline: 0;
        }

        /* Кнопки */
        QPushButton {
            background-color: #ffffff;
            color: #1e293b;
            border: 1px solid #cbd5e1;
            border-radius: 7px;
            padding: 7px 16px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #f1f5f9;
            border-color: #94a3b8;
        }
        QPushButton:disabled {
            background-color: #f1f5f9;
            color: #94a3b8;
            border-color: #e2e8f0;
        }

        QPushButton#primaryButton {
            background-color: #2563eb;
            color: #ffffff;
            border: none;
        }
        QPushButton#primaryButton:hover {
            background-color: #1d4ed8;
        }

        QPushButton#successButton {
            background-color: #10b981;
            color: #ffffff;
            border: none;
        }
        QPushButton#successButton:hover {
            background-color: #059669;
        }
        QPushButton#successButton:disabled {
            background-color: #a7f3d0;
            color: #ffffff;
        }

        QPushButton#dangerButton {
            background-color: #ffffff;
            color: #dc2626;
            border: 1px solid #fca5a5;
        }
        QPushButton#dangerButton:hover {
            background-color: #fee2e2;
        }
        QPushButton#dangerButton:disabled {
            background-color: #f8fafc;
            color: #cbd5e1;
            border-color: #e2e8f0;
        }

        /* Меню и строка состояния */
        QMenuBar {
            background-color: #ffffff;
            border-bottom: 1px solid #e2e8f0;
            padding: 2px;
        }
        QMenuBar::item:selected {
            background-color: #e2e8f0;
            border-radius: 4px;
        }
        QMenu {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 24px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #dbeafe;
            color: #1e3a8a;
        }
        QStatusBar {
            background-color: #ffffff;
            color: #64748b;
            border-top: 1px solid #e2e8f0;
        }
        /* Баннер уведомлений */
        QFrame#notificationBanner[severity="danger"] {
            background-color: #ffe4e6;
            border: 1px solid #fda4af;
            border-radius: 8px;
        }
        QFrame#notificationBanner[severity="danger"] QLabel {
            color: #9f1239;
            font-weight: 600;
            background: transparent;
        }
        QFrame#notificationBanner[severity="warning"] {
            background-color: #fef3c7;
            border: 1px solid #fcd34d;
            border-radius: 8px;
        }
        QFrame#notificationBanner[severity="warning"] QLabel {
            color: #92400e;
            font-weight: 600;
            background: transparent;
        }
        QPushButton#bannerCloseBtn {
            background: transparent;
            border: none;
            color: #64748b;
            font-weight: bold;
            padding: 0px;
        }
        QPushButton#bannerCloseBtn:hover {
            background-color: rgba(0, 0, 0, 0.08);
            border-radius: 6px;
        }
            /* Выпадающий календарь */
        QCalendarWidget QWidget {
            alternate-background-color: #f1f5f9;
        }
        QCalendarWidget QWidget#qt_calendar_navigationbar {
            background-color: #2563eb;
            padding: 4px;
        }
        QCalendarWidget QToolButton {
            color: #ffffff;
            background-color: transparent;
            font-weight: 600;
            border-radius: 4px;
            padding: 4px 8px;
        }
        QCalendarWidget QToolButton:hover {
            background-color: #1d4ed8;
        }
        QCalendarWidget QAbstractItemView:enabled {
            background-color: #ffffff;
            color: #1e293b;
            selection-background-color: #2563eb;
            selection-color: #ffffff;
        }
        QCalendarWidget QAbstractItemView:disabled {
            color: #94a3b8;
        }
    )";
}

QString ThemeManager::darkStyleSheet() {
    return R"(
        QMainWindow, QDialog {
            background-color: #0f172a;
            color: #e2e8f0;
            font-family: "Segoe UI", Arial, sans-serif;
            font-size: 13px;
        }

        QWidget {
            color: #e2e8f0;
        }

        /* Карточки сводки */
        QFrame#summaryCard {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 10px;
            padding: 8px;
        }
        QFrame#summaryCard[accent="blue"] {
            border-left: 4px solid #3b82f6;
        }
        QFrame#summaryCard[accent="emerald"] {
            border-left: 4px solid #10b981;
        }
        QFrame#summaryCard[accent="amber"] {
            border-left: 4px solid #f59e0b;
        }
        QLabel#cardTitle {
            color: #94a3b8;
            font-size: 12px;
            font-weight: 500;
            border: none;
            background: transparent;
        }
        QLabel#cardValue {
            color: #f8fafc;
            font-size: 19px;
            font-weight: 700;
            border: none;
            background: transparent;
        }
        QLabel#analyticsTotal {
            color: #f8fafc;
            font-size: 14px;
            font-weight: 600;
        }

        /* Вкладки */
        QTabWidget::pane {
            background-color: #1e293b;
            border: 1px solid #334155;
            border-radius: 10px;
            padding: 8px;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #0f172a;
            color: #94a3b8;
            padding: 8px 18px;
            margin-right: 4px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #1e293b;
            color: #60a5fa;
            border: 1px solid #334155;
            border-bottom: 2px solid #3b82f6;
        }
        QTabBar::tab:hover:!selected {
            background-color: #1e293b;
            color: #e2e8f0;
        }

        /* Таблицы */
        QTableWidget {
            background-color: #0f172a;
            alternate-background-color: #162032;
            gridline-color: #334155;
            border: 1px solid #334155;
            border-radius: 8px;
            selection-background-color: #1d4ed8;
            selection-color: #ffffff;
        }
        QTableWidget::item {
            padding: 6px 8px;
        }
        QHeaderView::section {
            background-color: #1e293b;
            color: #cbd5e1;
            padding: 8px;
            border: none;
            border-bottom: 1px solid #334155;
            font-weight: 600;
        }

        /* Поля ввода */
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit, QTextEdit {
            background-color: #0f172a;
            color: #f8fafc;
            border: 1px solid #475569;
            border-radius: 6px;
            padding: 6px 10px;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus,
        QDoubleSpinBox:focus, QDateEdit:focus, QTextEdit:focus {
            border: 1px solid #3b82f6;
        }
        QComboBox QAbstractItemView {
            background-color: #1e293b;
            color: #f8fafc;
            selection-background-color: #2563eb;
            border: 1px solid #475569;
        }

        /* Кнопки */
        QPushButton {
            background-color: #334155;
            color: #f8fafc;
            border: 1px solid #475569;
            border-radius: 7px;
            padding: 7px 16px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #475569;
        }
        QPushButton:disabled {
            background-color: #1e293b;
            color: #64748b;
            border-color: #334155;
        }

        QPushButton#primaryButton {
            background-color: #3b82f6;
            color: #ffffff;
            border: none;
        }
        QPushButton#primaryButton:hover {
            background-color: #2563eb;
        }

        QPushButton#successButton {
            background-color: #10b981;
            color: #ffffff;
            border: none;
        }
        QPushButton#successButton:hover {
            background-color: #059669;
        }
        QPushButton#successButton:disabled {
            background-color: #1e3a34;
            color: #64748b;
        }

        QPushButton#dangerButton {
            background-color: #1e293b;
            color: #f87171;
            border: 1px solid #7f1d1d;
        }
        QPushButton#dangerButton:hover {
            background-color: #450a0a;
        }
        QPushButton#dangerButton:disabled {
            background-color: #1e293b;
            color: #64748b;
            border-color: #334155;
        }

        /* Меню и строка состояния */
        QMenuBar {
            background-color: #1e293b;
            border-bottom: 1px solid #334155;
            padding: 2px;
        }
        QMenuBar::item:selected {
            background-color: #334155;
            border-radius: 4px;
        }
        QMenu {
            background-color: #1e293b;
            border: 1px solid #475569;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 24px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #2563eb;
            color: #ffffff;
        }
        QStatusBar {
            background-color: #1e293b;
            color: #94a3b8;
            border-top: 1px solid #334155;
        }
        /* Баннер уведомлений */
        QFrame#notificationBanner[severity="danger"] {
            background-color: #4c1d24;
            border: 1px solid #881337;
            border-radius: 8px;
        }
        QFrame#notificationBanner[severity="danger"] QLabel {
            color: #fecdd3;
            font-weight: 600;
            background: transparent;
        }
        QFrame#notificationBanner[severity="warning"] {
            background-color: #452c0e;
            border: 1px solid #92400e;
            border-radius: 8px;
        }
        QFrame#notificationBanner[severity="warning"] QLabel {
            color: #fde68a;
            font-weight: 600;
            background: transparent;
        }
        QPushButton#bannerCloseBtn {
            background: transparent;
            border: none;
            color: #cbd5e1;
            font-weight: bold;
            padding: 0px;
        }
        QPushButton#bannerCloseBtn:hover {
            background-color: rgba(255, 255, 255, 0.12);
            border-radius: 6px;
        }
            /* Выпадающий календарь */
        QCalendarWidget QWidget {
            alternate-background-color: #1e293b;
        }
        QCalendarWidget QWidget#qt_calendar_navigationbar {
            background-color: #1e293b;
            border-bottom: 1px solid #334155;
            padding: 4px;
        }
        QCalendarWidget QToolButton {
            color: #f8fafc;
            background-color: transparent;
            font-weight: 600;
            border-radius: 4px;
            padding: 4px 8px;
        }
        QCalendarWidget QToolButton:hover {
            background-color: #334155;
        }
        QCalendarWidget QAbstractItemView:enabled {
            background-color: #0f172a;
            color: #e2e8f0;
            selection-background-color: #3b82f6;
            selection-color: #ffffff;
        }
        QCalendarWidget QAbstractItemView:disabled {
            color: #475569;
        }
    )";
}