#include "AlertPopup.h"
#include <QGraphicsOpacityEffect>

AlertPopup::AlertPopup(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::Tool | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);

    messageLabel = new QLabel(this);
    messageLabel->setAlignment(Qt::AlignCenter);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(messageLabel);
    layout->setContentsMargins(10, 10, 10, 10);

    timer = new QTimer(this);
    timer->setSingleShot(true);
    connect(timer, &QTimer::timeout, this, &AlertPopup::fadeOut);

    hide();
}

void AlertPopup::showAlert(const QString &text, int delay, const QString &bgColor, const QString &borderColor) {
    messageLabel->setText(text);
    
    QString style = QString("QLabel { background-color: %1; border: 1px solid %2; border-radius: 5px; padding: 10px; color: white; }")
                        .arg(bgColor, borderColor);
    messageLabel->setStyleSheet(style);

    if (parentWidget()) {
        int x = parentWidget()->x() + (parentWidget()->width() - width()) / 2;
        int y = parentWidget()->y() + 35;
        move(x, y);
    }

    QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect(this);
    setGraphicsEffect(effect);
    effect->setOpacity(1.0);

    show();
    timer->start(delay);
}

void AlertPopup::fadeOut() {
    QGraphicsOpacityEffect *effect = static_cast<QGraphicsOpacityEffect*>(graphicsEffect());
    if (!effect) return;

    animation = new QPropertyAnimation(effect, "opacity", this);
    animation->setDuration(300);
    animation->setStartValue(1.0);
    animation->setEndValue(0.0);
    connect(animation, &QPropertyAnimation::finished, this, &AlertPopup::closePopup);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void AlertPopup::closePopup() {
    hide();
}