#ifndef CS2TYPES_H
#define CS2TYPES_H

#include <QString>
#include <QVector>

// Enums

// Inventory item for player

// Individual player frame data

// Team data

// Projectile in flight
struct Projectile {
    QString projectileType;
    int uniqueID;
    double x, y, z;
};

// Smoke info
struct SmokeInfo {
    int grenadeEntityID;
    int startTick;
    double x, y, z;
};

// Fire info
struct FireInfo {
    int uniqueID;
    double x, y, z;
};

// Weapon fire data
struct WeaponFireData {
    int weaponID;
    double x, y, z;
    int tick;
};

// Vector 3D
struct Vector3D {
    double x, y, z;
};

#endif // CS2TYPES_H
