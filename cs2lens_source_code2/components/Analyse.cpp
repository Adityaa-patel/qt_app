#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <map>
#include <optional>

// ==========================================
// 1. Data Structures (Replacing the 'any' type)
// ==========================================

struct Player {
    int hp;
    double x, y, z;
};

struct TeamFrame {
    std::vector<Player> players;
};

struct Frame {
    TeamFrame t;
    TeamFrame ct;
};

struct BombEvent {
    std::string bombAction; // e.g., "plant"
    double playerX, playerY, playerZ;
};

struct KillEvent {
    double victimX, victimY, victimZ;
};

struct RoundData {
    std::vector<Frame> frames;
    std::vector<BombEvent> bombEvents;
    std::vector<KillEvent> kills;
};

struct Coordinate {
    double x, y, z;
};

struct BombsiteInfo {
    Coordinate bombsiteA;
    Coordinate bombsiteB;
};

// Emulating your external './maps' import
extern std::map<std::string, BombsiteInfo> mapInfoAnalyse;


// ==========================================
// 2. Core Functions
// ==========================================

/**
 * Checks if a round has a specific versus type situation (e.g., 4v5, 5v4, 4v4)
 */
bool roundHasVersusType(const RoundData& roundData, const std::string& side, const std::string& versusType) {
    if (roundData.frames.empty()) {
        return false;
    }

    for (const auto& frame : roundData.frames) {
        // Equivalent to conditional assignment in JS
        const auto& sidePlayers = (side == "T") ? frame.t.players : frame.ct.players;
        const auto& opponentSidePlayers = (side == "T") ? frame.ct.players : frame.t.players;
        
        // Count alive players using std::count_if (replaces .filter().length)
        long long sideAliveCount = std::count_if(sidePlayers.begin(), sidePlayers.end(), [](const Player& p) {
            return p.hp > 0;
        });
        
        long long opponentAliveCount = std::count_if(opponentSidePlayers.begin(), opponentSidePlayers.end(), [](const Player& p) {
            return p.hp > 0;
        });
        
        bool isMatchingFrame = false;
        
        // Replaced JS String Switch with if-else chain
        if (versusType == "4v5") {
            isMatchingFrame = (sideAliveCount == 4 && opponentAliveCount == 5);
        } else if (versusType == "5v4") {
            isMatchingFrame = (sideAliveCount == 5 && opponentAliveCount == 4);
        } else if (versusType == "4v4") {
            isMatchingFrame = (sideAliveCount == 4 && opponentAliveCount == 4);
        }
        
        if (isMatchingFrame) {
            return true;
        }
    }
    
    return false;
}

/**
 * Calculates the distance between two points in 2D/3D space
 */
double calculateDistance(double x1, double y1, double z1, double x2, double y2, double z2) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    double dz = z2 - z1;
    // Multiplying is faster than std::pow(..., 2) in C++
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

/**
 * Determines which bombsite (A or B) had more action in a round
 * Returns std::optional<std::string>, which handles the "undefined" state safely.
 */
std::optional<std::string> determineBombsite(const RoundData& roundData, std::string mapName) {
    if (mapName.empty()) {
        return std::nullopt; // Replaces undefined
    }

    // Ensure mapName has 'de_' prefix
    std::string mapKey = (mapName.rfind("de_", 0) == 0) ? mapName : "de_" + mapName;
    
    // Check if map exists in mapInfoAnalyse map
    auto mapIt = mapInfoAnalyse.find(mapKey);
    if (mapIt == mapInfoAnalyse.end()) {
        return std::nullopt;
    }
    
    const BombsiteInfo& mapInfo = mapIt->second;

    // 1. Analyze bomb plant (Replaces roundData.bombEvents?.find)
    auto bombPlantIt = std::find_if(roundData.bombEvents.begin(), roundData.bombEvents.end(), [](const BombEvent& event) {
        return event.bombAction == "plant";
    });

    if (bombPlantIt != roundData.bombEvents.end()) {
        double distanceToA = calculateDistance(bombPlantIt->playerX, bombPlantIt->playerY, bombPlantIt->playerZ, mapInfo.bombsiteA.x, mapInfo.bombsiteA.y, mapInfo.bombsiteA.z);
        double distanceToB = calculateDistance(bombPlantIt->playerX, bombPlantIt->playerY, bombPlantIt->playerZ, mapInfo.bombsiteB.x, mapInfo.bombsiteB.y, mapInfo.bombsiteB.z);
        return (distanceToA < distanceToB) ? "A" : "B";
    }

    // If no plant, analyze kills and final positions
    int aPoints = 0;
    int bPoints = 0;

    // 2. Analyze kills
    for (const auto& kill : roundData.kills) {
        double distanceToA = calculateDistance(kill.victimX, kill.victimY, kill.victimZ, mapInfo.bombsiteA.x, mapInfo.bombsiteA.y, mapInfo.bombsiteA.z);
        double distanceToB = calculateDistance(kill.victimX, kill.victimY, kill.victimZ, mapInfo.bombsiteB.x, mapInfo.bombsiteB.y, mapInfo.bombsiteB.z);
        
        if (distanceToA < distanceToB) {
            aPoints++;
        } else {
            bPoints++;
        }
    }

    // 3. Analyze final positions of alive players
    if (!roundData.frames.empty()) {
        const auto& lastFrame = roundData.frames.back(); // Replaces roundData.frames[length - 1]
        
        // Helper lambda to process team players without duplicating code
        auto processPlayers = [&](const std::vector<Player>& players) {
            for (const auto& player : players) {
                if (player.hp > 0) {
                    double distanceToA = calculateDistance(player.x, player.y, player.z, mapInfo.bombsiteA.x, mapInfo.bombsiteA.y, mapInfo.bombsiteA.z);
                    double distanceToB = calculateDistance(player.x, player.y, player.z, mapInfo.bombsiteB.x, mapInfo.bombsiteB.y, mapInfo.bombsiteB.z);
                    
                    if (distanceToA < distanceToB) {
                        aPoints++;
                    } else {
                        bPoints++;
                    }
                }
            }
        };

        processPlayers(lastFrame.t.players);
        processPlayers(lastFrame.ct.players);
    }

    // Return results
    if (aPoints == bPoints) {
        return std::nullopt;
    }
    return (aPoints > bPoints) ? "A" : "B";
}





































































