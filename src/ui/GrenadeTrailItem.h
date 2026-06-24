#ifndef GRENADETRAILITEM_H
#define GRENADETRAILITEM_H

#include <QGraphicsItem>
#include <QPainterPath>
#include <QVector>
#include <QPointF>

enum class RectSelectionType { All, Landing, None };

class GrenadeTrailItem : public QGraphicsItem {
public:
    explicit GrenadeTrailItem(QGraphicsItem* parent = nullptr);

    // Replaces your React Props
    void updateData(
        const QVector<QPointF>& visualPositions,
        const QPointF& throwerPos,
        const QPointF& landingPos,
        bool active,
        bool hovered,
        bool disabled,
        RectSelectionType selectionType
    );

    // Required by Qt to know what area of the screen to redraw
    QRectF boundingRect() const override;

    // The actual drawing logic
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    QPainterPath m_trailPath;
    QPointF m_throwerPos;
    QPointF m_landingPos;
    
    bool m_active;
    bool m_hovered;
    bool m_disabled;
    RectSelectionType m_selectionType;
    
    QRectF m_bounds;
};

#endif // GRENADETRAILITEM_H