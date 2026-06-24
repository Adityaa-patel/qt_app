#ifndef FRAMEDATA_H
#define FRAMEDATA_H

#include <QString>
#include <QVector>
#include <QMap>
#include <cstdint>

// Enums
enum class Side { T, CT };

// Inventory item for player
struct InventoryItem {
    QString weaponName;
    QString weaponClass;
    int ammoInMagazine;
    int ammoInReserve;
};

// Individual player frame data
struct PlayerFrameData {
    QString matchID;
    int roundNum;
    qint64 steamID;
    QString name;
    QString shortName;
    QString team;
    QString side;
    
    double x, y, z;
    double viewX, viewY;
    
    bool isAlive;
    int hp;
    int armor;
    
    QString activeWeapon;
    QVector<InventoryItem> inventory;
    
    bool hasDefuse;
    bool hasBomb;
    bool hasHelmet;
    bool isDefusing;
    bool isBlinded;
    int blindedForTicks;
    
    int nextProjectileThrowTick = -1;
    int prevProjectileThrowTick = -1;
    
    int cash;
};

// Team aggregated frame data
struct TeamFrameData {
    int alivePlayers;
    QVector<PlayerFrameData> players;
};

// Projectile in flight
struct ProjectileData {
    QString projectileType;
    int uniqueID;
    double x, y, z;
};

// Smoke grenade effect
struct SmokeData {
    int grenadeEntityID;
    int startTick;
    double x, y, z;
};

// Fire effect
struct FireData {
    int uniqueID;
    double x, y, z;
};

// Bomb entity
struct BombData {
    double x, y, z;
};

// Complete frame snapshot
struct FrameData {
    int tick;
    TeamFrameData t;
    TeamFrameData ct;
    QVector<ProjectileData> projectiles;
    QVector<SmokeData> smokes;
    QVector<FireData> fires;
    BombData bomb;
    bool bombPlanted;
    QString clockTime;
};

// Grenade trajectory data
struct GrenadeData {
    int throwTick;
    int destroyTick;
    QString grenadeType;
    double grenadeX, grenadeY, grenadeZ;
    int entityId;
};

// Player damage event
struct DamageData {
    qint64 attackerSteamID;
    qint64 victimSteamID;
    QString weaponUsed;
    int damageAmount;
    bool isHeadshot;
    int tick;
};

// Kill event
struct KillData {
    qint64 attackerSteamID;
    qint64 victimSteamID;
    QString weapon;
    bool isHeadshot;
    bool isWallbang;
    int tick;
    double x, y;
};

// Round summary
struct RoundData {
    int roundNum;
    QString winnerSide; // "T" or "CT"
    QString reasonEnded;
    int tScore;
    int ctScore;
    QVector<KillData> kills;
    QVector<GrenadeData> grenades;
};

// Match metadata
struct MatchData {
    QString matchID;
    QString mapName;
    QString tTeamName;
    QString ctTeamName;
    int totalRounds;
    QVector<RoundData> rounds;
};

#endif // FRAMEDATA_H
