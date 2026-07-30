#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QSplitter>
#include <QProcess>
#include <QTimer>
#include <memory>
#include "models/replaymanager.h"
#include "ui/MapGraphicsView.h"
#include "ui/PlaybackTimelineWidget.h"
#include "ui/PlayerInfoWidget.h"
#include "ui/MatchesFilterWidget.h"
#include "ui/MatchStatsWidget.h"
#include "ui/TimelineEventsWidget.h"
#include "ui/OverlaySettings.h"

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
    
    void onRoundSelected(const QString &matchId, int roundNum);
    void onRunAnalyticsRequested(const QString &matchId, const QVector<int> &rounds, const QString &side);
    void onAnalyticsCompleted(const QVector<PlayerFrameData> &spatialPoints);
    void onAnalyticsProgress(int percent);
    void onAnalyticsFailed(const QString &error);
    void onOverlaySettingsChanged(const OverlaySettings &settings);

private:
    void createMenuBar();
    void createLayout();
    void connectSignals();

    std::unique_ptr<ReplayManager> m_replayManager;
    
    MatchesFilterWidget *m_filterWidget;
    MapGraphicsView *m_mapView;
    PlaybackTimelineWidget *m_playbackTimeline;
    QTabWidget *m_infoTabWidget;
    PlayerInfoWidget *m_playerInfoWidget;
    MatchStatsWidget *m_matchStatsWidget;
    TimelineEventsWidget *m_timelineTabWidget;
    
    QWidget *m_centralWidget;
    QSplitter *m_mainSplitter;
    QSplitter *m_rightSplitter;
    
    QLabel *m_statusLabel;
    QLabel *m_tickLabel;
    
    qint64 m_selectedPlayerSteamID = 0;
    QProcess *m_extractionProcess = nullptr;
    QTimer *m_extractionAnimTimer = nullptr;
    int m_extractionDotCount = 0;
    QString m_extractionLastLine;
    QString m_currentCsvPath;
    OverlaySettingsPanel *m_overlaySettingsPanel = nullptr;
};

#endif // MAINWINDOW_H
