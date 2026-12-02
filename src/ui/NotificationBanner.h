#pragma once

#include <QFrame>
#include <QString>
#include <QVector>

#include "models/Subscription.h"

class QLabel;
class QPropertyAnimation;
class QPushButton;

class NotificationBanner : public QFrame {
    Q_OBJECT

public:
    explicit NotificationBanner(QWidget* parent = nullptr);

    // Анализирует список подписок и показывает/скрывает баннер.
    // Возвращает текст уведомления (или пустую строку, если срочных платежей нет).
    QString updateNotifications(const QVector<Subscription>& subscriptions,
                                int warningDays = 3);

private slots:
    void onDismissClicked();
    void onAnimationFinished();

private:
    void showAnimated();
    void hideAnimated();

    QLabel* m_messageLabel = nullptr;
    QPushButton* m_closeBtn = nullptr;
    QPropertyAnimation* m_anim = nullptr;

    bool m_isHiding = false;
    bool m_dismissed = false;
    QString m_lastMessage;
};