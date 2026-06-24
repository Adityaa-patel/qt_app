#ifndef PROJECTILEITEM_H
#define PROJECTILEITEM_H
#include "CS2Types.h"

#include <QGraphicsItem>
#include <QPainterPath>
#include <QVector>
#include <QPointF>
#include <QColor>


class ProjectileItem : public QGraphicsItem {
public:
    explicit ProjectileItem(QGraphicsItem* parent = nullptr);

    // The data pipeline replacing your React props
    void updateData(
        const QPointF& currentPos,
        double currentZ,
        double endZ,
        const QVector<QPointF>& trailPositions,
        const QPointF& throwerPos,
        double currentTick,
        double startTick,
        double endTick,
        double angularVelocity,
        double startAngle,
        Side side,
        double opacity,
        const QPainterPath& mainShape, // Pre-parsed SVG paths
        const QPainterPath& extraShape
    );

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    // Core data
    QPointF m_actualPos;
    QPointF m_visualPos; // Position with fake depth offset
    QPointF m_shadowPos; 
    
    QPainterPath m_trailPath;
    QPainterPath m_mainShape;
    QPainterPath m_extraShape;
    
    double m_angle;
    double m_scaleBase;
    double m_scaleShadow;
    
    QColor m_mainColor;
    QColor m_extraColor;
    QColor m_strokeColor;
    QColor m_trailColor;
    
    QRectF m_bounds;
};

#endif // PROJECTILEITEM_H