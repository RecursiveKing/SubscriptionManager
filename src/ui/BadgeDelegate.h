#pragma once

#include <QColor>
#include <QString>
#include <QStyledItemDelegate>

class BadgeDelegate : public QStyledItemDelegate {
        Q_OBJECT;

public:
    enum class Mode {
        Category,
        Status
    };

    explicit BadgeDelegate(Mode mode, QObject* parent = nullptr);

    void paint(QPainter* painter,
               const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;

    QSize sizeHint(const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
    
    // Единая палитра категорий для таблицы и круговой диаграммы
    static QColor categoryColor(const QString& category);

private:
    Mode m_mode;
};