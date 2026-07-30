#ifndef REPLAYMANAGER_H
#define REPLAYMANAGER_H

#include <QObject>
#include <QString>
#include <QVector>
#include <QTimer>
#include <memory>
#include "../models/framedata.h"

class ReplayManager : public QObject {
    Q_OBJECT

public:
    explicit ReplayManager(QObject *parent = nullptr);
    
    bool loadDemo(const QString &demoPath);
    
    void play();
    void pause();
    void stop();
    void seekToTick(int tick);
    void nextFrame();
    void previousFrame();
    void seekToMatchTick(int matchTick);
    
    int getStartMatchTick() const;
    int getEndMatchTick() const;
    
    double getPlaybackSpeed() const { return m_playbackSpeed; }
    void setPlaybackSpeed(double speed);
    

    
    const FrameData& getCurrentFrame() const { return m_currentFrame; }
    const MatchData& getMatchData() const { return m_matchData; }
    
    int getCurrentTick() const { return m_currentTick; }
    int getTotalTicks() const { return m_totalTicks; }
    int getCurrentRound() const { return m_currentRound; }
    int getCurrentDurationMs() const { return m_currentDurationMs; }
    
    bool isPlaying() const { return m_isPlaying; }
    
    PlayerFrameData* findPlayer(qint64 steamID);
    
signals:
    void frameUpdated(const FrameData &frame);
    void playbackStarted();
    void playbackPaused();
    void playbackStopped();
    void demoLoaded(const MatchData &match);
    void demoLoadFailed(const QString &error);
    void tickChanged(int tick);
    void roundChanged(int roundNum);

private:
    void parseJsonRounds(const QString &filePath);
    void parseJsonSingleRound(const QString &filePath);
    void parseDemo(const QString &demoPath);
    void updateCurrentFrame();
    void scheduleNextFrame();
    
    bool m_isPlaying;
    int m_currentTick;
    int m_totalTicks;
    int m_currentRound;
    double m_playbackSpeed;
    int m_currentDurationMs = 125;
    QTimer *m_timer;
    
    QVector<FrameData> m_frames;
    FrameData m_currentFrame;
    MatchData m_matchData;
};

#endif // REPLAYMANAGER_H
