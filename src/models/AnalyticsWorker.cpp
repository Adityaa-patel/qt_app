#include "AnalyticsWorker.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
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

    QThread::msleep(400);

    if (hasFile) {
        emit progressUpdated(30);
        processRealJson(points);
    } else {
        emit analyticsFailed("No extracted round data found. Extract the demo first.");
        return;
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


