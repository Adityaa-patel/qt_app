#include "MarqueeSelectionTool.h"
#include <QPen>
#include <QBrush>
#include <QGuiApplication>
#include <cmath>

MarqueeSelectionTool::MarqueeSelectionTool(QGraphicsScene *scene, QObject *parent)
    : QObject(parent), m_scene(scene), m_isDragging(false) 
{
    // Initialize the visual rectangle
    m_gizmoItem = new QGraphicsRectItem();
    m_gizmoItem->setZValue(100); // Always on top
    m_gizmoItem->setVisible(false);
    
    updateGizmoVisuals(false);
    m_scene->addItem(m_gizmoItem);
}

QString MarqueeSelectionTool::getRectType(Qt::KeyboardModifiers modifiers) {
    // If ALT is held, return 'landing', otherwise 'all'
    return (modifiers & Qt::AltModifier) ? "landing" : "all";
}

void MarqueeSelectionTool::updateGizmoVisuals(bool isDragging) {
    QPen pen;
    pen.setCosmetic(true); // Keeps line 1px thick regardless of map zoom!
    pen.setWidth(1);
    pen.setStyle(Qt::DashLine);
    
    if (isDragging) {
        pen.setColor(QColor("#aaccaa"));
        m_gizmoItem->setBrush(QColor(160, 255, 160, 16)); // 0.065 opacity (~16/255)
    } else {
        pen.setColor(QColor("#888888"));
        m_gizmoItem->setBrush(QColor(160, 255, 160, 6)); // 0.025 opacity (~6/255)
    }
    
    m_gizmoItem->setPen(pen);
}

void MarqueeSelectionTool::handleMousePress(QGraphicsSceneMouseEvent *event) {
    if (event->button() != Qt::LeftButton) return;

    m_isDragging = true;
    m_startPoint = event->scenePos(); // Native SVG-equivalent coordinates!
    
    m_gizmoItem->setRect(QRectF(m_startPoint, m_startPoint));
    m_gizmoItem->setVisible(true);
    updateGizmoVisuals(true);

    emit selectionChanged(m_gizmoItem->rect(), getRectType(event->modifiers()), true, false);
}

void MarqueeSelectionTool::handleMouseMove(QGraphicsSceneMouseEvent *event) {
    if (!m_isDragging) return;

    QPointF currentPoint = event->scenePos();
    
    // Create a normalized rectangle (handles dragging up/left properly)
    QRectF newRect = QRectF(m_startPoint, currentPoint).normalized();
    m_gizmoItem->setRect(newRect);

    emit selectionChanged(newRect, getRectType(event->modifiers()), false, false);
}

void MarqueeSelectionTool::handleMouseRelease(QGraphicsSceneMouseEvent *event) {
    if (!m_isDragging || event->button() != Qt::LeftButton) return;
    
    m_isDragging = false;
    updateGizmoVisuals(false);

    QPointF currentPoint = event->scenePos();
    QRectF finalRect = QRectF(m_startPoint, currentPoint).normalized();

    // Check minimum size constraint
    if (finalRect.width() < MIN_SIZE || finalRect.height() < MIN_SIZE) {
        m_gizmoItem->setVisible(false);
        emit selectionChanged(std::nullopt, getRectType(event->modifiers()), false, false);
    } else {
        emit selectionChanged(finalRect, getRectType(event->modifiers()), false, true);
    }
}

/*// Inside MapGraphicsView.cpp
void MapGraphicsView::mousePressEvent(QMouseEvent *event) {
    // Map view pixel coordinates to Scene (World) coordinates
    QPointF scenePos = mapToScene(event->pos());
    // ... feed to MarqueeSelectionTool ...
    QGraphicsView::mousePressEvent(event);
}*/