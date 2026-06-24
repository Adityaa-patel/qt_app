#ifndef ANALYTICSWORKER_H
#define ANALYTICSWORKER_H

#include <QObject>
#include <QRunnable>
#include <QString>
#include <QVector>
#include "../models/framedata.h"

class AnalyticsWorker : public QObject, public QRunnable {
    Q_OBJECT

public:
    explicit AnalyticsWorker(const QString &matchId, const QString &mapName,
                             const QVector<int> &rounds, const QString &side,
                             const QStringList &jsonFilePaths);
    ~AnalyticsWorker() = default;

    void run() override;

signals:
    void progressUpdated(int percent);
    void analyticsCompleted(const QVector<PlayerFrameData> &spatialPoints);
    void analyticsFailed(const QString &error);

private:
    QString m_matchId;
    QString m_mapName;
    QVector<int> m_rounds;
    QString m_side;
    QStringList m_jsonFilePaths;

    void processRealJson(QVector<PlayerFrameData> &points);
    void generateMockClusters(QVector<PlayerFrameData> &points);
};

#endif // ANALYTICSWORKER_H
