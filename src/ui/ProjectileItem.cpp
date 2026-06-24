#include "ProjectileItem.h"
#include <QPainter>
#include <QPen>
#include <cmath>

ProjectileItem::ProjectileItem(QGraphicsItem* parent) 
    : QGraphicsItem(parent) {}

void ProjectileItem::updateData(
    const QPointF& currentPos, double currentZ, double endZ, 
    const QVector<QPointF>& trailPositions, const QPointF& throwerPos,
    double currentTick, double startTick, double endTick, 
    double angularVelocity, double startAngle, Side side, double opacity,
    const QPainterPath& mainShape, const QPainterPath& extraShape)
{
    m_mainShape = mainShape;
    m_extraShape = extraShape;

    double z = std::max(currentZ - endZ, 0.0);
    double fakeDepthRatio = 1.0 / 200.0;
    
    m_actualPos = currentPos;
    m_shadowPos = m_actualPos;
    m_visualPos = QPointF(m_actualPos.x() - z * fakeDepthRatio, m_actualPos.y() - z * fakeDepthRatio);

    m_scaleBase = std::min(std::max(0.025 + (z / 50000.0), 0.0), 0.05) * 800.0;
    m_scaleShadow = std::min(std::max(0.025 + (z / 25000.0), 0.0), 0.1) * 800.0;

    double t = (currentTick - startTick) / (endTick - startTick);
    m_angle = (t - 0.5) * angularVelocity * 270.0 + startAngle * 90.0;

    QColor baseColor = (side == Side::T) ? QColor(255, 157, 16) : QColor(17, 199, 256);
    baseColor.setAlphaF(opacity);

    double s = 0.1;
    m_strokeColor = QColor(baseColor.red() * s, baseColor.green() * s, baseColor.blue() * s, baseColor.alpha());
    m_trailColor = baseColor;
    m_trailColor.setAlphaF(0.45 * opacity);

    double extraMult = (side == Side::T) ? 1.5 : 10.0;
    m_extraColor = QColor(
        std::min(255.0, baseColor.red() * extraMult), 
        std::min(255.0, baseColor.green() * extraMult), 
        std::min(255.0, baseColor.blue() * extraMult), 
        baseColor.alpha()
    );

    m_trailPath.clear();
    m_trailPath.moveTo(m_visualPos);
    
    for (int i = trailPositions.size() - 1; i >= 0; --i) {
        m_trailPath.lineTo(trailPositions[i]);
    }
    
    QPointF throwerScreenPos(throwerPos.x() - z * fakeDepthRatio, throwerPos.y() - z * fakeDepthRatio);
    m_trailPath.lineTo(throwerScreenPos);

    m_bounds = m_trailPath.boundingRect()
               .united(QRectF(m_shadowPos, QSizeF(1, 1)))
               .united(QRectF(m_visualPos, QSizeF(1, 1)))
               .adjusted(-50, -50, 50, 50);

    update(); // Schedule redraw
}

QRectF ProjectileItem::boundingRect() const {
    return m_bounds;
}

void ProjectileItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) {
    Q_UNUSED(option);
    Q_UNUSED(widget);

    painter->setRenderHint(QPainter::Antialiasing);

    QPen trailPen(m_trailColor);
    trailPen.setCosmetic(true);
    trailPen.setWidth(1);
    
    QVector<qreal> dashes = {4.0, 6.0}; 
    trailPen.setDashPattern(dashes);
    
    painter->setPen(trailPen);
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(m_trailPath);

    painter->save();
    painter->translate(m_shadowPos);
    painter->rotate(m_angle);
    painter->scale(m_scaleShadow, m_scaleShadow);
    
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 64)); // 0.25 opacity
    painter->drawPath(m_mainShape);
    painter->restore();

    painter->save();
    painter->translate(m_visualPos);
    painter->rotate(m_angle);
    painter->scale(m_scaleBase, m_scaleBase);

    QPen strokePen(m_strokeColor);
    strokePen.setCosmetic(true);
    strokePen.setWidthF(0.1); // Scaled appropriately
    
    painter->setPen(strokePen);
    painter->setBrush(m_mainColor);
    painter->drawPath(m_mainShape);

    painter->setPen(Qt::NoPen);
    painter->setBrush(m_extraColor);
    painter->drawPath(m_extraShape);

    painter->restore();
}