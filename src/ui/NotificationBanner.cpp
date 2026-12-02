#include "NotificationBanner.h"

#include <QEasingCurve>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QStyle>

NotificationBanner::NotificationBanner(QWidget* parent)
    : QFrame(parent)
{
    setObjectName("notificationBanner");
    setFrameShape(QFrame::StyledPanel);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(14, 8, 10, 8);
    layout->setSpacing(10);

    m_messageLabel = new QLabel(this);
    m_messageLabel->setWordWrap(true);

    m_closeBtn = new QPushButton("✕", this);
    m_closeBtn->setObjectName("bannerCloseBtn");
    m_closeBtn->setFixedSize(28, 28);
    m_closeBtn->setToolTip("Скрыть уведомление");

    layout->addWidget(m_messageLabel, 1);
    layout->addWidget(m_closeBtn);

    // Анимация свойства maximumHeight позволяет плавно «разворачивать» и «сворачивать» виджет
    m_anim = new QPropertyAnimation(this, "maximumHeight", this);
    m_anim->setDuration(260);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);

    connect(m_closeBtn, &QPushButton::clicked,
            this, &NotificationBanner::onDismissClicked);
    connect(m_anim, &QPropertyAnimation::finished,
            this, &NotificationBanner::onAnimationFinished);

    // По умолчанию баннер скрыт и имеет нулевую высоту
    setMaximumHeight(0);
    hide();
}

QString NotificationBanner::updateNotifications(const QVector<Subscription>& subscriptions,
                                                int warningDays)
{
    QStringList overdueNames;
    QStringList todayNames;
    QStringList soonNames;

    for (const auto& sub : subscriptions) {
        if (!sub.active) {
            continue;
        }
        const int daysLeft = sub.daysUntilPayment();
        if (daysLeft < 0) {
            overdueNames << sub.name;
        } else if (daysLeft == 0) {
            todayNames << sub.name;
        } else if (daysLeft <= warningDays) {
            soonNames << QString("%1 (через %2 дн.)").arg(sub.name).arg(daysLeft);
        }
    }

    if (overdueNames.isEmpty() && todayNames.isEmpty() && soonNames.isEmpty()) {
        m_lastMessage.clear();
        m_dismissed = false;
        if (isVisible()) {
            hideAnimated();
        }
        return {};
    }

    QStringList parts;
    if (!overdueNames.isEmpty()) {
        parts << QString("Просрочено (%1): %2")
                     .arg(overdueNames.size())
                     .arg(overdueNames.join(", "));
    }
    if (!todayNames.isEmpty()) {
        parts << QString("Списание сегодня (%1): %2")
                     .arg(todayNames.size())
                     .arg(todayNames.join(", "));
    }
    if (!soonNames.isEmpty()) {
        parts << QString("Скоро списание (%1): %2")
                     .arg(soonNames.size())
                     .arg(soonNames.join(", "));
    }

    const QString message = parts.join("   •   ");

    // Если состав срочных платежей изменился, снова разрешаем показ баннера
    if (message != m_lastMessage) {
        m_lastMessage = message;
        m_dismissed = false;
    }

    m_messageLabel->setText(message);

    // Динамическое свойство severity переключает цвет баннера в QSS (красный / жёлтый)
    const QString severity = (!overdueNames.isEmpty() || !todayNames.isEmpty())
        ? "danger"
        : "warning";
    setProperty("severity", severity);
    style()->unpolish(this);
    style()->polish(this);

    if (!m_dismissed) {
        showAnimated();
    }

    return message;
}

void NotificationBanner::onDismissClicked() {
    m_dismissed = true;
    hideAnimated();
}

void NotificationBanner::showAnimated() {
    m_anim->stop();
    m_isHiding = false;

    // Временно снимаем ограничение высоты, чтобы Qt точно посчитал нужный размер текста
    setMaximumHeight(QWIDGETSIZE_MAX);
    const int targetHeight = qMax(sizeHint().height(), 44);

    if (!isVisible()) {
        setMaximumHeight(0);
        show();
    }

    m_anim->setStartValue(maximumHeight());
    m_anim->setEndValue(targetHeight);
    m_anim->start();
}

void NotificationBanner::hideAnimated() {
    if (!isVisible()) {
        return;
    }
    m_anim->stop();
    m_isHiding = true;

    m_anim->setStartValue(height());
    m_anim->setEndValue(0);
    m_anim->start();
}

void NotificationBanner::onAnimationFinished() {
    if (m_isHiding) {
        hide();
    } else {
        // После раскрытия снимаем жёсткий лимит высоты, чтобы при сужении окна текст мог переноситься
        setMaximumHeight(QWIDGETSIZE_MAX);
    }
}