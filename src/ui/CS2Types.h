#ifndef CS2TYPES_H
#define CS2TYPES_H

#include <QString>
#include <QVector>





struct Projectile {
    QString projectileType;
    int uniqueID;
    double x, y, z;
};

struct SmokeInfo {
    int grenadeEntityID;
    int startTick;
    double x, y, z;
};

struct FireInfo {
    int uniqueID;
    double x, y, z;
};

struct WeaponFireData {
    int weaponID;
    double x, y, z;
    int tick;
};

struct Vector3D {
    double x, y, z;
};

#endif // CS2TYPES_H
