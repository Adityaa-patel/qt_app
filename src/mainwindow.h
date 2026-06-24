#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QSplitter>
#include <QProcess>
#include <memory>
#include "models/replaymanager.h"
#include "ui/MapGraphicsView.h"
#include "ui/PlaybackTimelineWidget.h"
#include "ui/PlayerInfoWidget.h"
#include "ui/TimelineWidget.h"
#include "ui/MatchesFilterWidget.h"
#include "ui/MatchStatsWidget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void openDemo();
    void onDemoLoaded(const MatchData &match);
    void onFrameUpdated(const FrameData &frame);
    void onDemoLoadFailed(const QString &error);
    
    // Filtering and Analytics slots
    void onRoundSelected(const QString &matchId, int roundNum);
    void onRunAnalyticsRequested(const QString &matchId, const QVector<int> &rounds, const QString &side);
    void onAnalyticsCompleted(const QVector<PlayerFrameData> &spatialPoints);
    void onAnalyticsProgress(int percent);
    void onAnalyticsFailed(const QString &error);

private:
    void createMenuBar();
    void createLayout();
    void connectSignals();

    // Models
    std::unique_ptr<ReplayManager> m_replayManager;
    
    // UI Components - using translated widgets
    MatchesFilterWidget *m_filterWidget;
    MapGraphicsView *m_mapView;
    PlaybackTimelineWidget *m_playbackTimeline;
    TimelineWidget *m_timelineWidget;
    QTabWidget *m_infoTabWidget;
    PlayerInfoWidget *m_playerInfoWidget;
    MatchStatsWidget *m_matchStatsWidget;
    
    // Layout
    QWidget *m_centralWidget;
    QSplitter *m_mainSplitter;
    QSplitter *m_rightSplitter;
    
    // Status bar
    QLabel *m_statusLabel;
    QLabel *m_tickLabel;
    
    qint64 m_selectedPlayerSteamID = 0;
    QProcess *m_extractionProcess = nullptr;
};

#endif // MAINWINDOW_H
