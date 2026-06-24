#include "AnalyticsWorker.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QRandomGenerator>
#include <QThread>

AnalyticsWorker::AnalyticsWorker(const QString &matchId, const QString &mapName,
                                 const QVector<int> &rounds, const QString &side,
                                 const QStringList &jsonFilePaths)
    : m_matchId(matchId), m_mapName(mapName), m_rounds(rounds), m_side(side),
      m_jsonFilePaths(jsonFilePaths)
{
}

void AnalyticsWorker::run() {
    emit progressUpdated(10);
    
    QVector<PlayerFrameData> points;
    bool hasFile = !m_jsonFilePaths.isEmpty();

    // Simulate database query/processing delay to show progress bar in UI
    QThread::msleep(400);

    if (hasFile) {
        emit progressUpdated(30);
        processRealJson(points);
    } else {
        emit progressUpdated(40);
        generateMockClusters(points);
    }

    emit progressUpdated(90);
    QThread::msleep(100);
    emit progressUpdated(100);

    emit analyticsCompleted(points);
}

void AnalyticsWorker::processRealJson(QVector<PlayerFrameData> &points) {
    int totalFiles = m_jsonFilePaths.size();
    if (totalFiles == 0) return;

    for (int fileIdx = 0; fileIdx < totalFiles; ++fileIdx) {
        QFile file(m_jsonFilePaths[fileIdx]);
        if (!file.open(QIODevice::ReadOnly)) continue;

        QByteArray data = file.readAll();
        file.close();

        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isNull()) continue;

        QJsonObject rootObj = doc.object();
        QJsonArray frames = rootObj["frames"].toArray();
        
        int totalFrames = frames.size();
        if (totalFrames == 0) continue;

        // Sample frames to keep it responsive and light
        int step = 8; 

        QString filterSide = m_side.toUpper();

        for (int i = 0; i < totalFrames; i += step) {
            QJsonObject frameObj = frames[i].toObject();
            
            auto extractTeam = [&](const QJsonObject &teamObj, const QString &sideName) {
                if (!filterSide.isEmpty() && filterSide != sideName) return;

                QJsonArray players = teamObj["players"].toArray();
                for (const QJsonValue &pVal : players) {
                    QJsonObject pObj = pVal.toObject();
                    if (!pObj["isAlive"].toBool()) continue;

                    PlayerFrameData pData;
                    pData.x = pObj["x"].toDouble();
                    pData.y = pObj["y"].toDouble();
                    pData.z = pObj["z"].toDouble();
                    pData.name = pObj["name"].toString();
                    pData.side = sideName;
                    
                    points.push_back(pData);
                }
            };

            extractTeam(frameObj["t"].toObject(), "T");
            extractTeam(frameObj["ct"].toObject(), "CT");
        }
        
        int progress = 30 + ((fileIdx + 1) * 50) / totalFiles;
        emit progressUpdated(progress);
    }
}

void AnalyticsWorker::generateMockClusters(QVector<PlayerFrameData> &points) {
    // We generate clusters depending on map name and side
    QRandomGenerator *rand = QRandomGenerator::global();

    int pointCount = 600;
    
    // Base centers for different CS2 maps (approx coordinate spaces)
    double aX = 1500, aY = -500;
    double bX = -500, bY = 1500;

    QString normMap = m_mapName.toLower();
    if (normMap.contains("mirage")) {
        aX = 1000; aY = -1000;
        bX = -1000; bY = 1000;
    } else if (normMap.contains("ancient")) {
        aX = 1200; aY = -1200;
        bX = -1200; bY = 1200;
    } else if (normMap.contains("dust2")) {
        aX = 1000; aY = 800;
        bX = -1200; bY = 1200;
    }

    for (int i = 0; i < pointCount; ++i) {
        PlayerFrameData pData;
        pData.side = (rand->bounded(2) == 0) ? "T" : "CT";

        if (!m_side.isEmpty() && m_side != pData.side) {
            continue; // Skip if side doesn't match filter
        }

        // 70% cluster around bombsites, 30% scattered (spawns/mid)
        if (rand->bounded(100) < 70) {
            bool isA = (rand->bounded(2) == 0);
            double centerX = isA ? aX : bX;
            double centerY = isA ? aY : bY;

            // Gaussian-like distribution around center
            pData.x = centerX + rand->bounded(-150, 150);
            pData.y = centerY + rand->bounded(-150, 150);
        } else {
            // Scattered mid/spawn points
            pData.x = rand->bounded(-2500, 2500);
            pData.y = rand->bounded(-2500, 2500);
        }

        pData.z = 0;
        pData.name = QString("Player%1").arg(rand->bounded(1, 6));
        points.push_back(pData);
    }
}
