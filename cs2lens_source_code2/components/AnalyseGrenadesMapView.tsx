#include <vector>
#include <string>
#include <optional>
#include <map>

// ==========================================
// Base Types & Enums
// ==========================================

enum class RectType {
    All,
    Landing
};

enum class GrenadeType {
    HE, Flashbang, Smoke, Molotov, Decoy
};

struct Vector2D {
    double x;
    double y;
};

struct Vector3D {
    double x;
    double y;
    double z;
};

// ==========================================
// Demo Entities
// ==========================================

struct PlayerFrameData {
    int steamId; // Or uint64_t depending on your parser
    int hp;
    int armor;
    Vector3D position;
    Vector2D viewAngles;
};

struct Projectile {
    int entityId;
    GrenadeType type;
    Vector3D position;
    Vector3D velocity;
    int throwerSteamId;
};

// Represents a trajectory path for a thrown grenade
struct CachedProjectiles {
    std::map<int, std::vector<Vector3D>> trajectories; // EntityID -> List of positions
};

struct GrenadeData { // For explosions
    GrenadeType type;
    Vector3D position;
    int tick;
};

struct SmokeInfo {
    Vector3D position;
    int startTick;
    int endTick;
};

struct FireInfo {
    std::vector<Vector3D> fireFlames; // Molotovs spread out
    int startTick;
    int endTick;
};

// ==========================================
// The Main Payload (Sent to Frontend)
// ==========================================

struct MapViewPayload {
    bool upperView;
    std::string mapName;
    std::optional<int> currentTick;
    std::vector<int> currentTickRange;
    
    std::vector<PlayerFrameData> playerFrames;
    std::vector<int> players; // List of active player IDs
    
    std::vector<Projectile> projectiles;
    CachedProjectiles projectileCache;
    std::optional<CachedProjectiles> selectedProjectileCache;
    std::optional<int> hoveredProjectile;
    
    std::vector<GrenadeData> explosions;
    std::vector<SmokeInfo> smokes;
    std::vector<FireInfo> fires;
    
    std::optional<std::vector<double>> rect; // e.g., [x, y, width, height]
    std::optional<RectType> rectType;
};