#ifndef REPLAYOVERLAYMANAGER_H
#define REPLAYOVERLAYMANAGER_H

#include <QObject>
#include <QGraphicsScene>
#include <QVector>
#include <QMap>
#include <QString>
#include <QColor>
#include <optional>

// Assuming your types are defined in a shared header

class ReplayOverlayManager : public QObject {
    Q_OBJECT

public:
    explicit ReplayOverlayManager(QGraphicsScene *scene, QObject *parent = nullptr);
    ~ReplayOverlayManager() = default;

    // The data pipeline replacing your React props
    void updateOverlay(
        bool isUpperView,
        double currentTick,
        const QVector<PlayerFrameData>& playerFrames,
        const QVector<Projectile>& projectiles,
        const QVector<GrenadeData>& explosions,
        const QVector<SmokeInfo>& smokes,
        const QVector<FireInfo>& fires,
        const QVector<WeaponFireData>& weaponFires,
        const QVector<DamageData>& bullets,
        const QVector<DamageData>& damages,
        const QVector<KillData>& kills,
        const QVector<KillData>& deaths,
        std::optional<Vector3D> bomb,
        bool bombPlanted,
        double bombTimeLeft,
        bool bombDefusing,
        std::optional<int> activePlayerSteamId,
        std::optional<int> hoveredPlayerSteamId,
        std::optional<MatchRound> activeRound,
        std::optional<MatchRound> hoveredRound,
        const QMap<int, QColor>& playerColors,
        const QString& csVersion
    );

signals:
    // Translating your React callbacks (onPlayerClick, etc.) into Qt Signals
    void playerBeginHover(const QString& matchID, const QString& mapName, int roundNum, int steamID);
    void playerEndHover(const QString& matchID, const QString& mapName, int roundNum, int steamID);
    void playerClicked(const QString& matchID, const QString& mapName, int roundNum, int steamID);
    
    void rectSelectionChanged(const QRectF& recordingRect, const QString& rectType, bool dragStart, bool dragEnd);

private:
    QGraphicsScene *m_scene;

    // Internal maps to keep track of active QGraphicsItems
    // so we can move them instead of destroying/recreating them every frame
    QMap<int, QGraphicsItem*> m_playerBlips;
    QVector<QGraphicsItem*> m_bulletTracers;
    QGraphicsItem* m_bombIcon;

    void drawPlayers(const QVector<PlayerFrameData>& playerFrames, bool isUpperView);
    void drawBullets(const QVector<DamageData>& bullets);
    // ... other drawing helpers ...
};

#endif // REPLAYOVERLAYMANAGER_H