#include "ReplayOverlayItem.h"
#include <QPainter>

ReplayOverlayItem::ReplayOverlayItem(QGraphicsItem *parent) 
    : QGraphicsItem(parent), m_isUpperView(true) {}

QRectF ReplayOverlayItem::boundingRect() const {
    return QRectF(-5000, -5000, 10000, 10000);
}

void ReplayOverlayItem::updateData(
    const QVector<PlayerFrameData>& frames, 
    const QVector<DamageData>& bullets, 
    const QMap<int, QColor>& colors, 
    bool isUpperView) 
{
    m_playerFrames = frames;
    m_bullets = bullets;
    m_colors = colors;
    m_isUpperView = isUpperView;
    update();
}

void ReplayOverlayItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) {
    Q_UNUSED(option);
    Q_UNUSED(widget);

    painter->setRenderHint(QPainter::Antialiasing);

    for (const auto& frame : m_playerFrames) {
        if (!frame.isAlive) continue;

        QColor playerColor = m_colors.value(frame.steamID, Qt::white);
        
        QPen pen(Qt::black);
        pen.setCosmetic(true);
        pen.setWidth(1);

        painter->setPen(pen);
        painter->setBrush(playerColor);

        double radius = 15.0;
        painter->drawEllipse(QPointF(frame.x, frame.y), radius, radius);
    }

    QPen bulletPen(QColor(255, 255, 0, 150));
    bulletPen.setCosmetic(true);
    bulletPen.setWidth(2);
    painter->setPen(bulletPen);

    for (const auto& bullet : m_bullets) {
        painter->drawLine(QPointF(bullet.startX, bullet.startY), QPointF(bullet.endX, bullet.endY));
    }
}