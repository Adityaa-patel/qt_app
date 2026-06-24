#ifndef MARQUEESELECTIONTOOL_H
#define MARQUEESELECTIONTOOL_H

#include <QObject>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QPointF>
#include <QRectF>
#include <QString>

class MarqueeSelectionTool : public QObject {
    Q_OBJECT

public:
    explicit MarqueeSelectionTool(QGraphicsScene *scene, QObject *parent = nullptr);
    ~MarqueeSelectionTool() = default;

    // Call these from your MapGraphicsView's mouse event overrides
    void handleMousePress(QGraphicsSceneMouseEvent *event);
    void handleMouseMove(QGraphicsSceneMouseEvent *event);
    void handleMouseRelease(QGraphicsSceneMouseEvent *event);

signals:
    // Replaces your React rectChanged callback
    void selectionChanged(std::optional<QRectF> rect, const QString& rectType, bool dragStart, bool dragEnd);

private:
    QGraphicsScene *m_scene;
    QGraphicsRectItem *m_gizmoItem;
    
    bool m_isDragging;
    QPointF m_startPoint;
    
    const double MIN_SIZE = 0.5;
    
    QString getRectType(Qt::KeyboardModifiers modifiers);
    void updateGizmoVisuals(bool isDragging);
};

#endif // MARQUEESELECTIONTOOL_H