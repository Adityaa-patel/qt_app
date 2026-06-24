#ifndef GRENADEOVERLAYMANAGER_H
#define GRENADEOVERLAYMANAGER_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsPathItem>
#include <QGraphicsRectItem>
#include <QMap>
#include <QVector>
#include <QSet>

struct ProjectileInfo;
enum class RectSelectionType { All, Landing };

class GrenadeOverlayManager : public QObject {
    Q_OBJECT

public:
    explicit GrenadeOverlayManager(QGraphicsScene *scene, QObject *parent = nullptr);
    ~GrenadeOverlayManager();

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
    
    QMap<int, QGraphicsPathItem*> m_trailItems;
    
    QGraphicsRectItem *m_marqueeGizmo;

    void drawTrail(int uniqueId, const ProjectileInfo& p, bool isUpperView, bool isActive, bool isHovered, bool isDisabled);
};

#endif // GRENADEOVERLAYMANAGER_H