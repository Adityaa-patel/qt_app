#ifndef FRAMEDATA_H
#define FRAMEDATA_H

#include <QString>
#include <QVector>
#include <QMap>
#include <cstdint>

enum class Side { T, CT };

struct InventoryItem {
    QString weaponName;
    QString weaponClass;
    int ammoInMagazine;
    int ammoInReserve;
};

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
    bool tookMollyDamage;
    bool tookHEDamage;
    int blindedForTicks;
    
    int nextProjectileThrowTick = -1;
    int prevProjectileThrowTick = -1;
    
    int cash;
};

struct TeamFrameData {
    int alivePlayers;
    QVector<PlayerFrameData> players;
};

struct ProjectileData {
    QString projectileType;
    int uniqueID;
    double x, y, z;
};

struct SmokeData {
    int grenadeEntityID;
    int startTick;
    double x, y, z;
    double throwX, throwY, throwZ;  // Thrower position for trajectory line
    QString thrower;
    std::vector<std::pair<double, double>> trajectory;
};

struct FireData {
    int uniqueID;
    double x, y, z;
    double throwX, throwY, throwZ;  // Thrower position for trajectory line
    QString thrower;
    std::vector<std::pair<double, double>> trajectory;
};

struct NadeData {
    int entityID;
    int startTick;
    double x, y, z;
    double throwX, throwY, throwZ;
    QString thrower;
    std::vector<std::pair<double, double>> trajectory;
};

struct FlashData {
    int entityID;
    int startTick;
    double x, y, z;
    double throwX, throwY, throwZ;
    QString thrower;
    std::vector<std::pair<double, double>> trajectory;
};

struct BombData {
    double x, y, z;
};

struct FrameData {
    int tick;
    TeamFrameData t;
    TeamFrameData ct;
    QVector<ProjectileData> projectiles;
    QVector<SmokeData> smokes;
    QVector<FireData> fires;
    QVector<NadeData> nades;
    QVector<FlashData> flashes;
    BombData bomb;
    bool bombPlanted;
    QString clockTime;
};

struct GrenadeData {
    int throwTick;
    int destroyTick;
    QString grenadeType;
    double grenadeX, grenadeY, grenadeZ;
    int entityId;
};

struct DamageData {
    qint64 attackerSteamID;
    qint64 victimSteamID;
    QString weaponUsed;
    int damageAmount;
    bool isHeadshot;
    int tick;
};

struct KillData {
    qint64 attackerSteamID;
    qint64 victimSteamID;
    QString weapon;
    bool isHeadshot;
    bool isWallbang;
    int tick;
    double x, y;
};

struct RoundData {
    int roundNum;
    QString winnerSide; // "T" or "CT"
    QString reasonEnded;
    int tScore;
    int ctScore;
    QVector<KillData> kills;
    QVector<GrenadeData> grenades;
};

struct MatchData {
    QString matchID;
    QString mapName;
    QString tTeamName;
    QString ctTeamName;
    int totalRounds;
    QVector<RoundData> rounds;
};

#endif // FRAMEDATA_H
