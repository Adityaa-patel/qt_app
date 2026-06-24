#include "replaymanager.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

ReplayManager::ReplayManager(QObject *parent)
    : QObject(parent), m_isPlaying(false), m_currentTick(0), 
      m_totalTicks(0), m_currentRound(0), m_playbackSpeed(1.0)
{
    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &ReplayManager::nextFrame);
}

bool ReplayManager::loadDemo(const QString &demoPath) {
    QFileInfo fileInfo(demoPath);
    
    if (!fileInfo.exists()) {
        emit demoLoadFailed("Demo file not found: " + demoPath);
        return false;
    }
    
    try {
        // Determine file type by extension
        if (demoPath.endsWith(".json")) {
            // Sniff the file content to check if it is a single round detailed json
            QFile file(demoPath);
            if (!file.open(QIODevice::ReadOnly)) {
                emit demoLoadFailed("Failed to open JSON file: " + demoPath);
                return false;
            }
            QByteArray sample = file.read(1024);
            file.close();

            if (sample.contains("\"roundNum\"") || sample.contains("\"frames\"")) {
                parseJsonSingleRound(demoPath);
            } else {
                parseJsonRounds(demoPath);
            }
        } else if (demoPath.endsWith(".dem")) {
            // TODO: Implement CS2 demo parser (requires protobuf library)
            emit demoLoadFailed("CS2 .dem parsing not yet implemented. Use JSON format.");
            return false;
        } else {
            emit demoLoadFailed("Unsupported file format. Use .json or .dem");
            return false;
        }
        
        emit demoLoaded(m_matchData);
        return true;
    } catch (const std::exception &e) {
        emit demoLoadFailed(QString::fromStdString(e.what()));
        return false;
    }
}

void ReplayManager::parseJsonSingleRound(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error("Failed to open JSON file");
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isEmpty()) {
        throw std::runtime_error("Invalid JSON format");
    }
    
    QJsonObject rootObj = doc.object();
    
    m_matchData.matchID = rootObj["ctTeam"].toString() + "_vs_" + rootObj["tTeam"].toString() + "_round_" + QString::number(rootObj["roundNum"].toInt());
    m_matchData.mapName = rootObj["mapName"].toString();
    if (m_matchData.mapName.isEmpty()) m_matchData.mapName = "de_inferno"; // Default fallback
    if (!m_matchData.mapName.startsWith("de_")) {
        m_matchData.mapName = "de_" + m_matchData.mapName;
    }
    m_matchData.tTeamName = rootObj["tTeam"].toString();
    m_matchData.ctTeamName = rootObj["ctTeam"].toString();
    m_matchData.totalRounds = 1;
    
    RoundData round;
    round.roundNum = rootObj["roundNum"].toInt();
    round.winnerSide = rootObj["winningSide"].toString();
    round.reasonEnded = rootObj["roundEndReason"].toString();
    round.tScore = rootObj["tScore"].toInt();
    round.ctScore = rootObj["ctScore"].toInt();
    
    m_matchData.rounds.clear();
    m_matchData.rounds.push_back(round);

    QJsonArray framesArray = rootObj["frames"].toArray();
    m_frames.clear();
    
    for (const QJsonValue &frameVal : framesArray) {
        QJsonObject frameObj = frameVal.toObject();
        FrameData frame;
        frame.tick = frameObj["tick"].toInt();
        frame.clockTime = frameObj["clockTime"].toString();
        
        // T side
        QJsonObject tObj = frameObj["t"].toObject();
        frame.t.alivePlayers = tObj["alivePlayers"].toInt();
        QJsonArray tPlayers = tObj["players"].toArray();
        for (const QJsonValue &pVal : tPlayers) {
            QJsonObject pObj = pVal.toObject();
            PlayerFrameData pData;
            pData.steamID = static_cast<qint64>(pObj["steamID"].toDouble()); // 64-bit steamID
            pData.name = pObj["name"].toString();
            pData.side = "T";
            pData.x = pObj["x"].toDouble();
            pData.y = pObj["y"].toDouble();
            pData.z = pObj["z"].toDouble();
            pData.viewX = pObj["viewX"].toDouble();
            pData.viewY = pObj["viewY"].toDouble();
            pData.isAlive = pObj["isAlive"].toBool();
            pData.hp = pObj["hp"].toInt();
            pData.armor = pObj["armor"].toInt();
            pData.activeWeapon = pObj["activeWeapon"].toString();
            pData.isDefusing = pObj["isDefusing"].toBool();
            pData.isBlinded = pObj["isBlinded"].toBool();
            frame.t.players.push_back(pData);
        }
        
        // CT side
        QJsonObject ctObj = frameObj["ct"].toObject();
        frame.ct.alivePlayers = ctObj["alivePlayers"].toInt();
        QJsonArray ctPlayers = ctObj["players"].toArray();
        for (const QJsonValue &pVal : ctPlayers) {
            QJsonObject pObj = pVal.toObject();
            PlayerFrameData pData;
            pData.steamID = static_cast<qint64>(pObj["steamID"].toDouble());
            pData.name = pObj["name"].toString();
            pData.side = "CT";
            pData.x = pObj["x"].toDouble();
            pData.y = pObj["y"].toDouble();
            pData.z = pObj["z"].toDouble();
            pData.viewX = pObj["viewX"].toDouble();
            pData.viewY = pObj["viewY"].toDouble();
            pData.isAlive = pObj["isAlive"].toBool();
            pData.hp = pObj["hp"].toInt();
            pData.armor = pObj["armor"].toInt();
            pData.activeWeapon = pObj["activeWeapon"].toString();
            pData.isDefusing = pObj["isDefusing"].toBool();
            pData.isBlinded = pObj["isBlinded"].toBool();
            frame.ct.players.push_back(pData);
        }
        
        m_frames.push_back(frame);
    }
    
    m_totalTicks = m_frames.size();
    m_currentTick = 0;
    m_currentRound = round.roundNum;
    if (m_totalTicks > 0) {
        m_currentFrame = m_frames[0];
    }
}

void ReplayManager::parseJsonRounds(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error("Failed to open JSON file");
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isEmpty()) {
        throw std::runtime_error("Invalid JSON format");
    }
    
    QJsonObject rootObj = doc.object();
    
    // Iterate through match entries
    for (const QString& matchKey : rootObj.keys()) {
        QJsonArray rounds = rootObj[matchKey].toArray();
        
        if (rounds.isEmpty()) continue;
        
        // Parse first round to get match metadata
        QJsonObject firstRound = rounds[0].toObject();
        
        m_matchData.matchID = firstRound["match_id"].toString();
        m_matchData.mapName = firstRound["mapname"].toString();
        if (!m_matchData.mapName.startsWith("de_")) {
            m_matchData.mapName = "de_" + m_matchData.mapName;
        }
        m_matchData.tTeamName = firstRound["t_team"].toString();
        m_matchData.ctTeamName = firstRound["ct_team"].toString();
        m_matchData.totalRounds = rounds.size();
        
        // Parse each round
        for (const QJsonValue& roundVal : rounds) {
            QJsonObject roundObj = roundVal.toObject();
            
            RoundData round;
            round.roundNum = roundObj["roundnum"].toInt();
            round.winnerSide = roundObj["winning_side"].toString();
            round.reasonEnded = roundObj["round_end_reason"].toString();
            round.tScore = roundObj["t_score"].toInt();
            round.ctScore = roundObj["ct_score"].toInt();
            
            m_matchData.rounds.push_back(round);
        }
        
        // Estimate total ticks (assumes 64 tick rate, ~45 seconds per round)
        m_totalTicks = m_matchData.totalRounds * 2880; // 45 seconds * 64 ticks/sec
        m_currentTick = 0;
        
        return; // Use first match in file
    }
    
    throw std::runtime_error("No round data found in JSON");
}

void ReplayManager::generateSimulatedDemo(const QString &matchId, const QString &mapName, int roundNum) {
    m_matchData.matchID = matchId;
    m_matchData.mapName = mapName;
    m_matchData.totalRounds = 24;
    m_matchData.tTeamName = "The MongolZ";
    m_matchData.ctTeamName = "Lynn Vision";

    RoundData round;
    round.roundNum = roundNum;
    round.winnerSide = (roundNum % 2 == 0) ? "T" : "CT";
    round.reasonEnded = "BombDefused";
    round.tScore = 10;
    round.ctScore = 8;
    m_matchData.rounds.clear();
    m_matchData.rounds.push_back(round);

    m_frames.clear();
    int totalTicks = 1200; // ~20 seconds of playback

    // Coordinate centers for de_ancient (World coords)
    // Bombsite A is around x = 1200, y = -1200
    // Bombsite B is around x = -1200, y = 1200
    double targetX = (roundNum % 2 == 0) ? 1200 : -1200;
    double targetY = (roundNum % 2 == 0) ? -1200 : 1200;

    for (int t = 0; t < totalTicks; ++t) {
        FrameData frame;
        frame.tick = t;
        
        int secs = t / 64;
        frame.clockTime = QString("%1:%2").arg(secs / 60).arg(secs % 60, 2, 10, QChar('0'));
        
        frame.t.alivePlayers = 5;
        frame.ct.alivePlayers = 5;

        // MongolZ T side players moving towards site
        QStringList tNames = {"bLitz", "910", "Techno4K", "Senzu", "mzinho"};
        for (int i = 0; i < 5; ++i) {
            PlayerFrameData p;
            p.steamID = 1000 + i;
            p.name = tNames[i];
            p.side = "T";
            p.isAlive = (t < 1000 || i < 3); // some players die later
            
            // Linear movement from T spawn towards the target bombsite
            double progress = (double)t / totalTicks;
            p.x = -2000 + progress * (targetX - (-2000)) + i * 80;
            p.y = -2000 + progress * (targetY - (-2000)) + i * 80;
            p.z = 0;
            
            frame.t.players.push_back(p);
        }

        // Lynn Vision CT side players defending
        QStringList ctNames = {"Westmelon", "Language", "Starry", "z4kr", "Jee"};
        for (int i = 0; i < 5; ++i) {
            PlayerFrameData p;
            p.steamID = 2000 + i;
            p.name = ctNames[i];
            p.side = "CT";
            p.isAlive = (t < 900 || i < 4);
            
            // CTs starting at site defending
            p.x = targetX + std::sin((double)t / 50.0 + i) * 200;
            p.y = targetY + std::cos((double)t / 50.0 + i) * 200;
            p.z = 0;
            
            frame.ct.players.push_back(p);
        }

        m_frames.push_back(frame);
    }

    m_totalTicks = m_frames.size();
    m_currentTick = 0;
    m_currentRound = roundNum;
    if (m_totalTicks > 0) {
        m_currentFrame = m_frames[0];
    }

    emit demoLoaded(m_matchData);
    emit tickChanged(0);
}

void ReplayManager::parseDemo(const QString &demoPath) {
    // TODO: Implement CS2 demo file parser
    // This requires protobuf library to parse Source2 demo format
    
    m_currentTick = 0;
    m_totalTicks = 0;
    m_currentRound = 0;
    m_frames.clear();
}

void ReplayManager::play() {
    if (!m_isPlaying && m_totalTicks > 0) {
        m_isPlaying = true;
        scheduleNextFrame();
        emit playbackStarted();
    }
}

void ReplayManager::pause() {
    if (m_isPlaying) {
        m_isPlaying = false;
        m_timer->stop();
        emit playbackPaused();
    }
}

void ReplayManager::stop() {
    m_isPlaying = false;
    m_timer->stop();
    m_currentTick = 0;
    m_currentRound = 0;
    updateCurrentFrame();
    emit playbackStopped();
}

void ReplayManager::setPlaybackSpeed(double speed) {
    if (speed > 0.0) {
        m_playbackSpeed = speed;
        if (m_isPlaying) {
            m_timer->stop();
            scheduleNextFrame();
        }
    }
}

void ReplayManager::scheduleNextFrame() {
    if (!m_isPlaying || m_frames.isEmpty() || m_currentTick >= m_totalTicks - 1) {
        if (m_currentTick >= m_totalTicks - 1) {
            pause(); // Auto-pause at the end
        }
        return;
    }

    int currentFrameTick = m_frames[m_currentTick].tick;
    int nextFrameTick = m_frames[m_currentTick + 1].tick;
    int tickDelta = nextFrameTick - currentFrameTick;
    
    // Fallback if ticks are missing or backwards (should not happen in valid demo)
    if (tickDelta <= 0) tickDelta = 8;
    
    // 64 tick rate -> 15.625 ms per tick
    double realMs = tickDelta * (1000.0 / 64.0);
    
    m_currentDurationMs = static_cast<int>(realMs / m_playbackSpeed);
    if (m_currentDurationMs < 1) m_currentDurationMs = 1;
    
    m_timer->start(m_currentDurationMs);
}

void ReplayManager::seekToTick(int tick) {
    if (tick >= 0 && tick < m_totalTicks) {
        m_currentTick = tick;
        
        // Find which round this tick belongs to
        for (const auto &round : m_matchData.rounds) {
            // TODO: Associate ticks with rounds properly
            m_currentRound = round.roundNum;
        }
        
        updateCurrentFrame();
        emit tickChanged(tick);
    }
}

void ReplayManager::nextFrame() {
    if (m_currentTick < m_totalTicks - 1) {
        seekToTick(m_currentTick + 1);
        if (m_isPlaying) {
            scheduleNextFrame();
        }
    }
}

void ReplayManager::previousFrame() {
    if (m_currentTick > 0) {
        seekToTick(m_currentTick - 1);
    }
}

PlayerFrameData* ReplayManager::findPlayer(qint64 steamID) {
    if (m_currentTick >= 0 && m_currentTick < m_frames.size()) {
        auto &frame = m_frames[m_currentTick];
        
        for (auto &player : frame.t.players) {
            if (player.steamID == steamID) {
                return &player;
            }
        }
        
        for (auto &player : frame.ct.players) {
            if (player.steamID == steamID) {
                return &player;
            }
        }
    }
    
    return nullptr;
}

void ReplayManager::updateCurrentFrame() {
    if (m_currentTick >= 0 && m_currentTick < m_frames.size()) {
        m_currentFrame = m_frames[m_currentTick];
        emit frameUpdated(m_currentFrame);
    }
}
