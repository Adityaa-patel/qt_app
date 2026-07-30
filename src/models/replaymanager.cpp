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
    m_timer->setTimerType(Qt::PreciseTimer);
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
        if (demoPath.endsWith(".json")) {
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
            pData.cash = pObj["cash"].toInt();
            pData.activeWeapon = pObj["activeWeapon"].toString();
            pData.isDefusing = pObj["isDefusing"].toBool();
            pData.isBlinded = pObj["isBlinded"].toBool();
            pData.tookMollyDamage = pObj["tookMollyDamage"].toBool();
            pData.tookHEDamage = pObj["tookHEDamage"].toBool();
            frame.t.players.push_back(pData);
        }
        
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
            pData.cash = pObj["cash"].toInt();
            pData.activeWeapon = pObj["activeWeapon"].toString();
            pData.isDefusing = pObj["isDefusing"].toBool();
            pData.isBlinded = pObj["isBlinded"].toBool();
            pData.tookMollyDamage = pObj["tookMollyDamage"].toBool();
            pData.tookHEDamage = pObj["tookHEDamage"].toBool();
            frame.ct.players.push_back(pData);
        }
        
        // Parse active smoke clouds
        QJsonArray smokesArray = frameObj["smokes"].toArray();
        for (const QJsonValue &sVal : smokesArray) {
            QJsonObject sObj = sVal.toObject();
            SmokeData smoke;
            smoke.grenadeEntityID = sObj["entityid"].toInt();
            smoke.startTick = frame.tick;
            smoke.x = sObj["x"].toDouble();
            smoke.y = sObj["y"].toDouble();
            smoke.z = sObj["z"].toDouble();
            smoke.throwX = sObj["throwX"].toDouble();
            smoke.throwY = sObj["throwY"].toDouble();
            smoke.throwZ = sObj["throwZ"].toDouble();
            smoke.thrower = sObj["thrower"].toString();
            QJsonArray trajArray = sObj["trajectory"].toArray();
            for (const QJsonValue &tv : trajArray) {
                QJsonArray pt = tv.toArray();
                if (pt.size() >= 2) smoke.trajectory.push_back({pt[0].toDouble(), pt[1].toDouble()});
            }
            frame.smokes.push_back(smoke);
        }
        
        // Parse active fire zones (molotov/incendiary)
        QJsonArray firesArray = frameObj["fires"].toArray();
        for (const QJsonValue &fVal : firesArray) {
            QJsonObject fObj = fVal.toObject();
            FireData fire;
            fire.uniqueID = fObj["entityid"].toInt();
            fire.x = fObj["x"].toDouble();
            fire.y = fObj["y"].toDouble();
            fire.z = fObj["z"].toDouble();
            fire.throwX = fObj["throwX"].toDouble();
            fire.throwY = fObj["throwY"].toDouble();
            fire.throwZ = fObj["throwZ"].toDouble();
            fire.thrower = fObj["thrower"].toString();
            QJsonArray trajArray = fObj["trajectory"].toArray();
            for (const QJsonValue &tv : trajArray) {
                QJsonArray pt = tv.toArray();
                if (pt.size() >= 2) fire.trajectory.push_back({pt[0].toDouble(), pt[1].toDouble()});
            }
            frame.fires.push_back(fire);
        }
        
        // Parse active HE grenades
        QJsonArray nadesArray = frameObj["nades"].toArray();
        for (const QJsonValue &nVal : nadesArray) {
            QJsonObject nObj = nVal.toObject();
            NadeData nade;
            nade.entityID = nObj["entityid"].toInt();
            nade.startTick = nObj["startTick"].toInt();
            nade.x = nObj["x"].toDouble();
            nade.y = nObj["y"].toDouble();
            nade.z = nObj["z"].toDouble();
            nade.throwX = nObj["throwX"].toDouble();
            nade.throwY = nObj["throwY"].toDouble();
            nade.throwZ = nObj["throwZ"].toDouble();
            nade.thrower = nObj["thrower"].toString();
            QJsonArray trajArray = nObj["trajectory"].toArray();
            for (const QJsonValue &tv : trajArray) {
                QJsonArray pt = tv.toArray();
                if (pt.size() >= 2) nade.trajectory.push_back({pt[0].toDouble(), pt[1].toDouble()});
            }
            frame.nades.push_back(nade);
        }

        // Parse active flashes
        QJsonArray flashesArray = frameObj["flashes"].toArray();
        for (const QJsonValue &fVal : flashesArray) {
            QJsonObject fObj = fVal.toObject();
            FlashData flash;
            flash.entityID = fObj["entityid"].toInt();
            flash.startTick = fObj["startTick"].toInt();
            flash.x = fObj["x"].toDouble();
            flash.y = fObj["y"].toDouble();
            flash.z = fObj["z"].toDouble();
            flash.throwX = fObj["throwX"].toDouble();
            flash.throwY = fObj["throwY"].toDouble();
            flash.throwZ = fObj["throwZ"].toDouble();
            flash.thrower = fObj["thrower"].toString();
            QJsonArray trajArray = fObj["trajectory"].toArray();
            for (const QJsonValue &tv : trajArray) {
                QJsonArray pt = tv.toArray();
                if (pt.size() >= 2) flash.trajectory.push_back({pt[0].toDouble(), pt[1].toDouble()});
            }
            frame.flashes.push_back(flash);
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
    
    for (const QString& matchKey : rootObj.keys()) {
        QJsonArray rounds = rootObj[matchKey].toArray();
        
        if (rounds.isEmpty()) continue;
        
        QJsonObject firstRound = rounds[0].toObject();
        
        m_matchData.matchID = firstRound["match_id"].toString();
        m_matchData.mapName = firstRound["mapname"].toString();
        if (!m_matchData.mapName.startsWith("de_")) {
            m_matchData.mapName = "de_" + m_matchData.mapName;
        }
        m_matchData.tTeamName = firstRound["t_team"].toString();
        m_matchData.ctTeamName = firstRound["ct_team"].toString();
        m_matchData.totalRounds = rounds.size();
        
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
        
        m_totalTicks = m_matchData.totalRounds * 2880; // 45 seconds * 64 ticks/sec
        m_currentTick = 0;
        
        return; // Use first match in file
    }
    
    throw std::runtime_error("No round data found in JSON");
}



void ReplayManager::parseDemo(const QString &demoPath) {
    
    m_currentTick = 0;
    m_totalTicks = 0;
    m_currentRound = 0;
    m_frames.clear();
}

void ReplayManager::play() {
    if (!m_isPlaying && m_totalTicks > 0) {
        if (m_currentTick >= m_totalTicks - 1) {
            seekToTick(0);
        }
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
    
    if (tickDelta <= 0) tickDelta = 8;
    
    double realMs = tickDelta * (1000.0 / 64.0);
    
    m_currentDurationMs = static_cast<int>(realMs / m_playbackSpeed);
    if (m_currentDurationMs < 1) m_currentDurationMs = 1;
    
    m_timer->start(m_currentDurationMs);
}

void ReplayManager::seekToTick(int tick) {
    if (tick >= 0 && tick < m_totalTicks) {
        m_currentTick = tick;
        
        for (const auto &round : m_matchData.rounds) {
            m_currentRound = round.roundNum;
        }
        
        updateCurrentFrame();
        emit tickChanged(tick);
    }
}

void ReplayManager::seekToMatchTick(int matchTick) {
    if (m_frames.isEmpty()) return;
    
    // Find the closest frame index
    int bestIdx = 0;
    int minDiff = std::abs(m_frames[0].tick - matchTick);
    
    for (int i = 1; i < m_frames.size(); ++i) {
        int diff = std::abs(m_frames[i].tick - matchTick);
        if (diff < minDiff) {
            minDiff = diff;
            bestIdx = i;
        }
        if (m_frames[i].tick > matchTick) {
            break; // Since ticks are sorted
        }
    }
    
    seekToTick(bestIdx);
}

int ReplayManager::getStartMatchTick() const {
    if (m_frames.isEmpty()) return 0;
    return m_frames.first().tick;
}

int ReplayManager::getEndMatchTick() const {
    if (m_frames.isEmpty()) return 0;
    return m_frames.last().tick;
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
