#ifndef ANALYSEMANAGER_H
#define ANALYSEMANAGER_H

#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QString>
#include <QSet>
#include <QVector>
#include <QMap>

struct MatchRound {
    QString matchId;
    QString mapName;
    int roundNum;
};

class AnalyseManager : public QWidget {
    Q_OBJECT

public:
    explicit AnalyseManager(QWidget *parent = nullptr);
    ~AnalyseManager() = default;

signals:
    void tickChanged(double newTick);
    void playbackStateChanged(bool isPlaying);
    void playbackSpeedChanged(double newSpeed);
    void viewLayerChanged(bool isUpperView);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void updatePlaybackFrame();

private:
    void togglePlayback();
    void changePlaybackSpeed(bool faster);
    void toggleUpperView();
    void processCurrentTickData();

    QTimer *playbackTimer;
    QElapsedTimer elapsedTimer;

    bool autoPlay = false;
    double playbackSpeed = 1.0;
    double currentTick = 0.0;
    double maxTick = 10000.0;
    bool upperView = true;
    QString currentMapName;

    QVector<QString> currentAnalysisType = {"replay"};
    QVector<QString> currentSides = {"T"};
    
    QSet<QString> selectedRounds;
    
    QVector<double> marqueeRect;
};

#endif