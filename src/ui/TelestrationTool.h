#ifndef TELESTRATIONTOOL_H
#define TELESTRATIONTOOL_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsPathItem>
#include <QGraphicsSceneMouseEvent>
#include <QColor>
#include <QList>

class TelestrationTool : public QObject {
    Q_OBJECT

public:
    explicit TelestrationTool(QGraphicsScene *scene, QObject *parent = nullptr);
    ~TelestrationTool() = default;

    void setActive(bool isActive);
    void setPaintColor(const QColor& color);

    // Call these from your MapGraphicsView's mouse events
    bool handleMousePress(QGraphicsSceneMouseEvent *event);
    bool handleMouseMove(QGraphicsSceneMouseEvent *event);
    bool handleMouseRelease(QGraphicsSceneMouseEvent *event);

public slots:
    void undoLastStroke();
    void clearAllStrokes();

private:
    QGraphicsScene *m_scene;
    bool m_isActive;
    QColor m_currentColor;

    QGraphicsPathItem *m_currentStroke;
    QPainterPath m_currentPath;

    // Keep track of strokes for the Undo function
    QList<QGraphicsPathItem*> m_completedStrokes; 
};

#endif // TELESTRATIONTOOL_H