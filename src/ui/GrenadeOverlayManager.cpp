#include "GrenadeOverlayManager.h"
#include <QPen>

GrenadeOverlayManager::GrenadeOverlayManager(QGraphicsScene *scene, QObject *parent)
    : QObject(parent), m_scene(scene) 
{
    m_marqueeGizmo = new QGraphicsRectItem();
    
    QPen gizmoPen(Qt::white);
    gizmoPen.setCosmetic(true); // Keeps it 1px wide regardless of map zoom
    gizmoPen.setStyle(Qt::DashLine);
    
    m_marqueeGizmo->setPen(gizmoPen);
    m_marqueeGizmo->setBrush(QColor(255, 255, 255, 40)); // Semi-transparent white fill
    m_marqueeGizmo->setZValue(100); // Always draw on top
    m_marqueeGizmo->setVisible(false);
    
    m_scene->addItem(m_marqueeGizmo);
}

GrenadeOverlayManager::~GrenadeOverlayManager() {
    m_trailItems.clear();
}

void GrenadeOverlayManager::updateOverlay(
    bool isUpperView,
    double currentTick,
    const QVector<int>& activePlayers,
    const QMap<int, ProjectileInfo>& projectileCache,
    const QSet<int>& selectedProjectileIds,
    int hoveredProjectileId,
    const QRectF& selectionRect,
    std::optional<RectSelectionType> rectType) 
{
    if (!selectionRect.isNull() && selectionRect.isValid()) {
        m_marqueeGizmo->setRect(selectionRect);
        m_marqueeGizmo->setVisible(true);
    } else {
        m_marqueeGizmo->setVisible(false);
    }

    QSet<int> processedIds;

    for (auto it = projectileCache.constBegin(); it != projectileCache.constEnd(); ++it) {
        int uniqueId = it.key();
        const ProjectileInfo& p = it.value();

        bool hasSelectedCache = !selectedProjectileIds.isEmpty();
        bool isSelected = selectedProjectileIds.contains(uniqueId);
        
        if (activePlayers.contains(p.throwerSteamId) || (hasSelectedCache && isSelected)) {
            
            bool isHovered = (hoveredProjectileId == uniqueId);
            bool isDisabled = rectType.has_value() && (hasSelectedCache && !isSelected);

            drawTrail(uniqueId, p, isUpperView, isSelected, isHovered, isDisabled);
            processedIds.insert(uniqueId);
        }
    }

    for (auto it = m_trailItems.begin(); it != m_trailItems.end();) {
        if (!processedIds.contains(it.key())) {
            m_scene->removeItem(it.value());
            delete it.value();
            it = m_trailItems.erase(it);
        } else {
            ++it;
        }
    }
}

void GrenadeOverlayManager::drawTrail(int uniqueId, const ProjectileInfo& p, bool isUpperView, bool isActive, bool isHovered, bool isDisabled) {
    QGraphicsPathItem *trailItem;
    
    if (m_trailItems.contains(uniqueId)) {
        trailItem = m_trailItems.value(uniqueId);
    } else {
        trailItem = new QGraphicsPathItem();
        m_scene->addItem(trailItem);
        m_trailItems.insert(uniqueId, trailItem);
    }

    QPainterPath path;
    if (!p.positions.isEmpty()) {
        path.moveTo(p.positions.first().x, p.positions.first().y);
        for (int i = 1; i < p.positions.size(); ++i) {
            path.lineTo(p.positions[i].x, p.positions[i].y);
        }
    }
    trailItem->setPath(path);

    QPen pen;
    pen.setCosmetic(true); // Replaces React scaleFactor magic!
    
    if (isDisabled) {
        pen.setColor(QColor(100, 100, 100, 50)); // Grayed out
        pen.setWidth(1);
    } else if (isHovered) {
        pen.setColor(Qt::white);
        pen.setWidth(3);
    } else if (isActive) {
        pen.setColor(Qt::yellow); // Or whatever logic SVGGrenadeAnalysisTrail used
        pen.setWidth(2);
    } else {
        pen.setColor(Qt::white);
        pen.setWidth(1);
    }
    
    trailItem->setPen(pen);
    
    trailItem->setZValue(isHovered ? 10 : (isActive ? 5 : 1));
}