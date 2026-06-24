#include "GrenadeTrailItem.h"
#include <QPainter>
#include <QPen>

GrenadeTrailItem::GrenadeTrailItem(QGraphicsItem* parent) 
    : QGraphicsItem(parent), m_active(false), m_hovered(false), m_disabled(false), m_selectionType(RectSelectionType::None) {}

void GrenadeTrailItem::updateData(
    const QVector<QPointF>& visualPositions, 
    const QPointF& throwerPos, 
    const QPointF& landingPos, 
    bool active, 
    bool hovered, 
    bool disabled, 
    RectSelectionType selectionType) 
{
    m_throwerPos = throwerPos;
    m_landingPos = landingPos;
    m_active = active;
    m_hovered = hovered;
    m_disabled = disabled;
    m_selectionType = selectionType;

    // 1. Construct the Trajectory Path
    m_trailPath.clear();
    m_trailPath.moveTo(m_throwerPos);
    
    for (const QPointF& pos : visualPositions) {
        m_trailPath.lineTo(pos);
    }
    m_trailPath.lineTo(m_landingPos);

    // 2. Calculate bounding box (Includes path, endpoints, and a small buffer for line thickness)
    m_bounds = m_trailPath.boundingRect().united(QRectF(m_throwerPos, QSizeF(0,0))).united(QRectF(m_landingPos, QSizeF(0,0)));
    m_bounds.adjust(-10, -10, 10, 10); 

    // Tell Qt to schedule a redraw
    update();
}

QRectF GrenadeTrailItem::boundingRect() const {
    return m_bounds;
}

void GrenadeTrailItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) {
    Q_UNUSED(option);
    Q_UNUSED(widget);

    painter->setRenderHint(QPainter::Antialiasing);

    // --- 1. Color & Styling Logic (Translating the React conditionals) ---
    int alpha = m_active ? 255 : 127; // 1.0 or 0.5 opacity
    
    QColor baseColor = m_active ? QColor(224, 224, 224, alpha) : QColor(192, 192, 192, alpha);
    QColor throwerColor = (m_selectionType == RectSelectionType::All) ? baseColor : QColor(192, 192, 192, alpha);
    QColor landingColor = (m_selectionType == RectSelectionType::Landing) ? baseColor : QColor(192, 192, 192, alpha);
    QColor hoverColor(128, 236, 128, alpha); // Bright Green

    if (m_selectionType == RectSelectionType::All && m_active) {
        throwerColor = hoverColor;
        landingColor = hoverColor;
    } else if (m_selectionType == RectSelectionType::Landing && m_active) {
        landingColor = hoverColor;
    }

    if (m_hovered) {
        baseColor = hoverColor;
        throwerColor = hoverColor;
        landingColor = hoverColor;
    }

    // --- 2. Draw the Trajectory Line ---
    if (!m_disabled) {
        QPen trailPen(baseColor);
        trailPen.setCosmetic(true); // Replaces scaleFactor math!
        trailPen.setWidth(m_hovered ? 3 : 1);
        
        if (!m_hovered) {
            trailPen.setStyle(Qt::DashLine); // Replaces strokeDasharray="0.5, 0.25"
        }
        
        painter->setPen(trailPen);
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(m_trailPath);
    }

    // --- 3. Draw the Thrower Start Circle ---
    if (m_selectionType != RectSelectionType::Landing || !m_disabled) {
        QPen throwerPen(throwerColor);
        throwerPen.setCosmetic(true);
        throwerPen.setWidth((m_selectionType == RectSelectionType::All && m_active) ? 2 : 1);
        
        painter->setPen(throwerPen);
        painter->setBrush(Qt::transparent); // fill="rgb(0,0,0,0)"
        
        // Fixed radius of 4 pixels (Cosmetic)
        painter->drawEllipse(m_throwerPos, 4.0, 4.0); 
    }

    // --- 4. Draw the Landing "X" ---
    QPen landingPen(landingColor);
    landingPen.setCosmetic(true);
    landingPen.setWidth(m_active ? 2 : 1);
    painter->setPen(landingPen);

    // Fixed radius of 3 pixels for the X (Cosmetic)
    double r = 3.0; 
    painter->drawLine(m_landingPos + QPointF(-r, -r), m_landingPos + QPointF(r, r));
    painter->drawLine(m_landingPos + QPointF(r, -r), m_landingPos + QPointF(-r, r));
}