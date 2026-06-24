#include <QCoreApplication>
#include <QImage>
#include <QFile>
#include <QDebug>
#include "src/models/AnalyticsWorker.h"
#include "src/ui/HeatmapGraphicsItem.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    QString matchId = "extracted_spirit_vs_falcons_m1_anubis";
    QString mapName = "de_anubis";
    QVector<int> rounds;
    for(int i=1; i<=15; i++) rounds.push_back(i); // test with 15 rounds
    QString side = ""; // all
    
    QString basePath = "/home/useryay/Projects/scrap/src_code/src/qt_app/extracted_match_data/";
    QString extractedFolder = "spirit-vs-falcons-m1-anubis";
    QStringList jsonPaths;
    for (int r : rounds) {
        jsonPaths.append(basePath + extractedFolder + QString("/round_%1.json").arg(r));
    }
    
    AnalyticsWorker worker(matchId, mapName, rounds, side, jsonPaths);
    
    QObject::connect(&worker, &AnalyticsWorker::analyticsCompleted, [&](const QVector<PlayerFrameData> &spatialPoints) {
        qDebug() << "Analytics completed, got" << spatialPoints.size() << "points";
        HeatmapGraphicsItem heatmap;
        heatmap.updateData(spatialPoints, 1.0, true, QRectF(0, 0, 1024, 1024), mapName);
        qDebug() << "Heatmap generated";
        app.quit();
    });
    
    worker.run();
    
    return app.exec();
}
