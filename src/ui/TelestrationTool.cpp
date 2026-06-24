#include "TelestrationTool.h"
#include <QPen>

TelestrationTool::TelestrationTool(QGraphicsScene *scene, QObject *parent)
    : QObject(parent), m_scene(scene), m_isActive(false), m_currentColor(Qt::red), m_currentStroke(nullptr) 
{}

void TelestrationTool::setActive(bool isActive) {
    m_isActive = isActive;
}

void TelestrationTool::setPaintColor(const QColor& color) {
    m_currentColor = color;
}

bool TelestrationTool::handleMousePress(QGraphicsSceneMouseEvent *event) {
    if (!m_isActive || event->button() != Qt::LeftButton) return false;

    m_currentPath = QPainterPath();
    m_currentPath.moveTo(event->scenePos());

    m_currentStroke = new QGraphicsPathItem(m_currentPath);
    
    QPen pen(m_currentColor);
    pen.setCosmetic(true); // Keeps the drawn line the same thickness regardless of map zoom
    pen.setWidth(3);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    
    m_currentStroke->setPen(pen);
    m_currentStroke->setZValue(9999); // Draw on top of everything
    
    m_scene->addItem(m_currentStroke);

    return true; // Event consumed
}

bool TelestrationTool::handleMouseMove(QGraphicsSceneMouseEvent *event) {
    if (!m_isActive || !m_currentStroke) return false;

    m_currentPath.lineTo(event->scenePos());
    m_currentStroke->setPath(m_currentPath);

    return true;
}

bool TelestrationTool::handleMouseRelease(QGraphicsSceneMouseEvent *event) {
    if (!m_isActive || !m_currentStroke || event->button() != Qt::LeftButton) return false;

    m_completedStrokes.append(m_currentStroke);
    m_currentStroke = nullptr;

    return true;
}

void TelestrationTool::undoLastStroke() {
    if (m_completedStrokes.isEmpty()) return;

    QGraphicsPathItem *lastStroke = m_completedStrokes.takeLast();
    m_scene->removeItem(lastStroke);
    delete lastStroke;
}

void TelestrationTool::clearAllStrokes() {
    for (QGraphicsPathItem *stroke : std::as_const(m_completedStrokes)) {
        m_scene->removeItem(stroke);
        delete stroke;
    }
    m_completedStrokes.clear();
}