#include "BadgeDelegate.h"
#include "ThemeManager.h"

#include <QApplication>
#include <QPainter>
#include <QStyle>

BadgeDelegate::BadgeDelegate(Mode mode, QObject* parent)
    : QStyledItemDelegate(parent)
    , m_mode(mode)
{
}

QColor BadgeDelegate::categoryColor(const QString& category) {
    const QString low = category.toLower();
    if (low.contains("стриминг") || low.contains("музык")) return QColor("#8b5cf6"); // фиолетовый
    if (low.contains("облак") || low.contains("софт"))     return QColor("#3b82f6"); // синий
    if (low.contains("связь") || low.contains("интернет")) return QColor("#06b6d4"); // бирюзовый
    if (low.contains("спорт") || low.contains("здоров"))   return QColor("#10b981"); // изумрудный
    if (low.contains("игр"))                               return QColor("#f59e0b"); // янтарный
    if (low.contains("образован") || low.contains("книг")) return QColor("#ec4899"); // розовый
    if (low.contains("транспорт") || low.contains("авто")) return QColor("#f97316"); // оранжевый

    // Для пользовательских категорий — стабильный цвет по хешу названия
    static const QList<QColor> fallback = {
        QColor("#6366f1"), QColor("#14b8a6"), QColor("#ef4444"),
        QColor("#84cc16"), QColor("#0ea5e9"), QColor("#d946ef")
    };
    return fallback[qHash(low) % fallback.size()];
}

void BadgeDelegate::paint(QPainter* painter,
                          const QStyleOptionViewItem& option,
                          const QModelIndex& index) const
{
    // Рисуем стандартный фон ячейки (выделение, чередование строк, подсветку срочности), но без текста
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    const QString text = opt.text;
    opt.text.clear();

    const QStyle* style = opt.widget ? opt.widget->style() : QApplication::style();
    style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

    if (text.isEmpty()) {
        return;
    }

    const bool isDark = (ThemeManager::currentTheme() == Theme::Dark);
    QColor accent;

    if (m_mode == Mode::Category) {
        accent = categoryColor(text);
    } else {
        const bool isActive = (text == "Активна");
        accent = isActive ? QColor("#10b981") : QColor("#64748b");
    }

    // Полупрозрачная подложка бейджа и контрастный текст
    QColor bgColor = accent;
    bgColor.setAlpha(isDark ? 55 : 32);

    QColor textColor = isDark ? accent.lighter(140) : accent.darker(130);
    if (m_mode == Mode::Status && text != "Активна") {
        textColor = isDark ? QColor("#94a3b8") : QColor("#475569");
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QFont badgeFont = opt.font;
    badgeFont.setPointSizeF(qMax(8.5, badgeFont.pointSizeF() - 0.5));
    badgeFont.setWeight(QFont::DemiBold);
    painter->setFont(badgeFont);

    const QFontMetrics fm(badgeFont);
    const int padX = 10;
    const int pillHeight = 22;
    const int pillWidth = qMin(opt.rect.width() - 10, fm.horizontalAdvance(text) + padX * 2);

    const int x = (m_mode == Mode::Status)
        ? opt.rect.center().x() - pillWidth / 2
        : opt.rect.left() + 8;
    const int y = opt.rect.center().y() - pillHeight / 2;

    const QRect pillRect(x, y, pillWidth, pillHeight);

    painter->setPen(Qt::NoPen);
    painter->setBrush(bgColor);
    painter->drawRoundedRect(pillRect, pillHeight / 2.0, pillHeight / 2.0);

    painter->setPen(textColor);
    const QString elided = fm.elidedText(text, Qt::ElideRight, pillWidth - padX);
    painter->drawText(pillRect, Qt::AlignCenter, elided);

    painter->restore();
}

QSize BadgeDelegate::sizeHint(const QStyleOptionViewItem& option,
                              const QModelIndex& index) const
{
    QSize base = QStyledItemDelegate::sizeHint(option, index);
    return QSize(base.width() + 26, qMax(base.height(), 36));
}