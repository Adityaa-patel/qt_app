#ifndef GRENADEOVERLAYMANAGER_H
#define GRENADEOVERLAYMANAGER_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsPathItem>
#include <QGraphicsRectItem>
#include <QMap>
#include <QVector>
#include <QSet>

// Assuming these match your previous data structure translations
struct ProjectileInfo;
enum class RectSelectionType { All, Landing };

class GrenadeOverlayManager : public QObject {
    Q_OBJECT

public:
    explicit GrenadeOverlayManager(QGraphicsScene *scene, QObject *parent = nullptr);
    ~GrenadeOverlayManager();

    // The equivalent of your React props payload
    void updateOverlay(
        bool isUpperView,
        double currentTick,
        const QVector<int>& activePlayers,
        const QMap<int, ProjectileInfo>& projectileCache,
        const QSet<int>& selectedProjectileIds,
        int hoveredProjectileId,
        const QRectF& selectionRect,
        std::optional<RectSelectionType> rectType
    );

private:
    QGraphicsScene *m_scene;
    
    // We keep track of the drawn trails so we can update/remove them without 
    // wiping the entire scene every tick. (EntityID -> PathItem)
    QMap<int, QGraphicsPathItem*> m_trailItems;
    
    // The equivalent of <AnalyseRectGizmo />
    QGraphicsRectItem *m_marqueeGizmo;

    void drawTrail(int uniqueId, const ProjectileInfo& p, bool isUpperView, bool isActive, bool isHovered, bool isDisabled);
};

#endif // GRENADEOVERLAYMANAGER_H