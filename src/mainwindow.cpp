#include "mainwindow.h"
#include "models/DatabaseManager.h"
#include "AppPaths.h"
#include "models/AnalyticsWorker.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include <QFileInfo>
#include <QThreadPool>
#include <QSqlQuery>
#include <QSqlError>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_replayManager(std::make_unique<ReplayManager>(this))
{
    setWindowTitle("CS2 Demoo - Replay Viewer");
    setGeometry(100, 100, 1600, 900);
    
    createMenuBar();
    createLayout();
    connectSignals();
    
    statusBar()->showMessage("Initializing...");

    QString dbPath = AppPaths::dbPath();
    auto& dbManager = DatabaseManager::instance();
    if (dbManager.initialize(dbPath)) {
        dbManager.scanExtractedData();
        m_filterWidget->updateMatchQuery();
        statusBar()->showMessage("Ready");

        // Check if there are any demos that still need extraction
        QDir demosDir(AppPaths::demosDir());
        QDir extractedDir(AppPaths::extractedDataDir());
        bool needsExtraction = false;
        for (const QFileInfo &fi : demosDir.entryInfoList(QStringList() << "*.dem", QDir::Files)) {
            QString base = fi.baseName();
            QString statsPath = extractedDir.filePath(base + "/match_stats.json");
            if (!QFileInfo::exists(statsPath)) {
                needsExtraction = true;
                break;
            }
        }

        if (needsExtraction) {
            m_extractionProcess = new QProcess(this);
            m_extractionProcess->setProgram("python3");
            m_extractionProcess->setArguments({
                AppPaths::extractDemoScript(),
                AppPaths::demosDir(),
                AppPaths::extractedDataDir()
            });

            // Cycling dots animation timer for extraction status
            m_extractionAnimTimer = new QTimer(this);
            m_extractionAnimTimer->setInterval(500);
            m_extractionLastLine = "Extracting demos";
            connect(m_extractionAnimTimer, &QTimer::timeout, this, [this]() {
                m_extractionDotCount = (m_extractionDotCount % 3) + 1;
                QString dots = QString(".").repeated(m_extractionDotCount);
                statusBar()->showMessage(m_extractionLastLine + dots);
            });

            connect(m_extractionProcess, &QProcess::readyReadStandardOutput, this, [this]() {
                QString out = m_extractionProcess->readAllStandardOutput();
                QStringList lines = out.split('\n', Qt::SkipEmptyParts);
                if (!lines.isEmpty()) {
                    m_extractionLastLine = "Extracting: " + lines.last().trimmed();
                }
            });

            connect(m_extractionProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                    this, [this](int exitCode, QProcess::ExitStatus) {
                m_extractionAnimTimer->stop();
                if (exitCode == 0) {
                    statusBar()->showMessage("Extraction complete. Updating database...");
                    DatabaseManager::instance().scanExtractedData();
                    m_filterWidget->updateMatchQuery();
                    statusBar()->showMessage("All demos processed and database updated");
                } else {
                    statusBar()->showMessage("Demo extraction finished with errors");
                }
            });

            m_extractionProcess->start();
            m_extractionAnimTimer->start();
        }
    } else {
        statusBar()->showMessage("Database initialization failed!");
    }
}

MainWindow::~MainWindow() {
    QThreadPool::globalInstance()->clear();
    
    if (m_extractionAnimTimer) m_extractionAnimTimer->stop();
    if (m_extractionProcess && m_extractionProcess->state() != QProcess::NotRunning) {
        m_extractionProcess->kill();
        m_extractionProcess->waitForFinished(500);
    }
}

void MainWindow::createMenuBar() {
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));
    
    QAction *openAction = fileMenu->addAction(tr("&Open Demo"));
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openDemo);
    
    fileMenu->addSeparator();
    
    QAction *exitAction = fileMenu->addAction(tr("E&xit"));
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    
    QMenu *viewMenu = menuBar()->addMenu(tr("&View"));
    viewMenu->addAction(tr("&Reset View"));
    viewMenu->addAction(tr("&Zoom In"));
    viewMenu->addAction(tr("&Zoom Out"));
    viewMenu->addSeparator();

    QAction *overlaySettingsAction = viewMenu->addAction(tr("&Overlay Settings..."));
    overlaySettingsAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Comma));
    connect(overlaySettingsAction, &QAction::triggered, this, [this]() {
        if (!m_overlaySettingsPanel) {
            m_overlaySettingsPanel = new OverlaySettingsPanel(this);
            connect(m_overlaySettingsPanel, &OverlaySettingsPanel::settingsChanged,
                    this, &MainWindow::onOverlaySettingsChanged);
        }
        m_overlaySettingsPanel->show();
        m_overlaySettingsPanel->raise();
        m_overlaySettingsPanel->activateWindow();
    });

    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(tr("&About"));
}

void MainWindow::createLayout() {
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(m_centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    setStyleSheet("QMainWindow { background-color: #111115; } "
                  "QSplitter::handle { background-color: #2d2d37; width: 1px; } "
                  "QSplitter::handle:horizontal { width: 1px; } "
                  "QSplitter::handle:vertical { height: 1px; }");
    
    m_mainSplitter = new QSplitter(Qt::Horizontal);
    
    m_filterWidget = new MatchesFilterWidget(m_centralWidget);
    m_mainSplitter->addWidget(m_filterWidget);
    
    QWidget *middleWidget = new QWidget(m_centralWidget);
    QVBoxLayout *middleLayout = new QVBoxLayout(middleWidget);
    middleLayout->setContentsMargins(0, 0, 0, 0);
    middleLayout->setSpacing(0);
    
    m_mapView = new MapGraphicsView();
    middleLayout->addWidget(m_mapView, 1); // Map expands to fill space
    
    m_playbackTimeline = new PlaybackTimelineWidget();
    middleLayout->addWidget(m_playbackTimeline);
    
    m_mainSplitter->addWidget(middleWidget);
    
    m_rightSplitter = new QSplitter(Qt::Vertical, m_centralWidget);
    
    m_infoTabWidget = new QTabWidget(m_rightSplitter);
    m_infoTabWidget->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #2d2d37; border-radius: 4px; }"
        "QTabBar::tab { background: #15151a; color: #a0a0a5; padding: 6px 12px; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
        "QTabBar::tab:selected { background: #262631; color: #ffffff; }"
    );
    
    m_playerInfoWidget = new PlayerInfoWidget(m_infoTabWidget);
    m_matchStatsWidget = new MatchStatsWidget(m_infoTabWidget);
    m_timelineTabWidget = new TimelineEventsWidget(m_infoTabWidget);
    
    m_infoTabWidget->addTab(m_playerInfoWidget, "Player Info");
    m_infoTabWidget->addTab(m_matchStatsWidget, "Match Stats");
    m_infoTabWidget->addTab(m_timelineTabWidget, "Timeline");
    
    m_rightSplitter->addWidget(m_infoTabWidget);
    m_rightSplitter->setStretchFactor(0, 1);
    
    m_mainSplitter->addWidget(m_rightSplitter);
    
    m_mainSplitter->setStretchFactor(0, 1); // sidebar
    m_mainSplitter->setStretchFactor(1, 3); // middle layout (map + playback)
    m_mainSplitter->setStretchFactor(2, 1); // player info / timeline
    
    mainLayout->addWidget(m_mainSplitter, 1);
    
    m_statusLabel = new QLabel("No demo loaded");
    m_tickLabel = new QLabel("Tick: 0");
    
    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_tickLabel);
    
    statusBar()->setStyleSheet(
        "QStatusBar { background-color: #111115; color: #a0a0a5; border-top: 1px solid #2d2d37; min-height: 22px; }"
        "QLabel { color: #a0a0a5; font-size: 11px; }"
    );
}

void MainWindow::connectSignals() {
    connect(m_replayManager.get(), &ReplayManager::demoLoaded, 
            this, &MainWindow::onDemoLoaded);
    connect(m_replayManager.get(), &ReplayManager::demoLoadFailed,
            this, &MainWindow::onDemoLoadFailed);
    connect(m_replayManager.get(), &ReplayManager::frameUpdated,
            this, &MainWindow::onFrameUpdated);
    connect(m_replayManager.get(), &ReplayManager::playbackStarted, this, [this]() {
        onFrameUpdated(m_replayManager->getCurrentFrame());
    });
    connect(m_replayManager.get(), &ReplayManager::playbackPaused, this, [this]() {
        onFrameUpdated(m_replayManager->getCurrentFrame());
    });
    
    connect(m_mapView, &MapGraphicsView::playerClicked, this, [this](qint64 steamID) {
        m_selectedPlayerSteamID = steamID;
        onFrameUpdated(m_replayManager->getCurrentFrame());
    });
            
    connect(m_filterWidget, &MatchesFilterWidget::roundSelected,
            this, &MainWindow::onRoundSelected);
    connect(m_filterWidget, &MatchesFilterWidget::runAnalyticsRequested,
            this, &MainWindow::onRunAnalyticsRequested);

    connect(m_filterWidget, &MatchesFilterWidget::matchSelected, this, [this](const QString& matchId) {
        m_matchStatsWidget->loadMatchStats(matchId);
        
        QSqlQuery query(DatabaseManager::instance().database());
        query.prepare("SELECT file_path, map_name FROM matches WHERE match_id = :match_id");
        query.bindValue(":match_id", matchId);
        if (query.exec() && query.next()) {
            QString filePath = query.value(0).toString();
            QString mapName = query.value(1).toString();
            m_mapView->updateMap(mapName, true, 0, 0, 1.0);
            m_mapView->clearHeatmap();
            m_mapView->clearPlayers();
            m_replayManager->pause();
            
            QString extractedFolder = filePath;
            if (extractedFolder.endsWith(".dem")) {
                extractedFolder = extractedFolder.chopped(4);
            }
            m_currentCsvPath = AppPaths::extractedDataDir() + "/" + extractedFolder + "/match_events.csv";
            m_timelineTabWidget->clearEvents();
        }
    });

    connect(m_timelineTabWidget, &TimelineEventsWidget::eventClicked, this, [this](int tick) {
        m_replayManager->seekToMatchTick(tick);
    });

    connect(m_playbackTimeline, &PlaybackTimelineWidget::playToggled, this, [this](bool playing) {
        if (playing) m_replayManager->play();
        else m_replayManager->pause();
    });
    connect(m_playbackTimeline, &PlaybackTimelineWidget::speedToggled, this, [this]() {
        double currentSpeed = m_replayManager->getPlaybackSpeed();
        double newSpeed = 1.0;
        if (currentSpeed == 1.0) newSpeed = 2.0;
        else if (currentSpeed == 2.0) newSpeed = 4.0;
        else if (currentSpeed == 4.0) newSpeed = 0.5;
        else if (currentSpeed == 0.5) newSpeed = 1.0;
        m_replayManager->setPlaybackSpeed(newSpeed);
        onFrameUpdated(m_replayManager->getCurrentFrame());
    });
    connect(m_playbackTimeline, &PlaybackTimelineWidget::tickChanged, this, [this](double tick) {
        m_replayManager->seekToTick(static_cast<int>(tick));
    });
}

void MainWindow::openDemo() {
    QString fileName = QFileDialog::getOpenFileName(this,
        tr("Open Demo File"), "",
        tr("CS2 Demo Files (*.dem);;JSON Files (*.json);;All Files (*)"));
    
    if (!fileName.isEmpty()) {
        m_statusLabel->setText("Loading: " + QFileInfo(fileName).fileName());
        if (!m_replayManager->loadDemo(fileName)) {
            m_statusLabel->setText("Failed to load demo file");
        }
    }
}

void MainWindow::onDemoLoaded(const MatchData &match) {
    m_statusLabel->setText(QString("Loaded: %1 - %2 vs %3")
        .arg(match.mapName, match.tTeamName, match.ctTeamName));
    
    m_mapView->updateMap(match.mapName, true, 0, 0, 1.0);
    m_mapView->clearHeatmap();
    onFrameUpdated(m_replayManager->getCurrentFrame());
    
    if (!m_currentCsvPath.isEmpty()) {
        int startTick = m_replayManager->getStartMatchTick();
        int endTick = m_replayManager->getEndMatchTick();
        m_timelineTabWidget->loadEventsForRound(m_currentCsvPath, startTick, endTick);
    }
}

void MainWindow::onFrameUpdated(const FrameData &frame) {
    m_tickLabel->setText(QString("Tick: %1").arg(frame.tick));
    
    m_playerInfoWidget->updateData(frame);
    
    int animationDuration = m_replayManager->getCurrentDurationMs();
    m_mapView->updatePlayers(frame, animationDuration);
    m_mapView->updateGrenades(frame);

    m_playbackTimeline->updateData(
        m_replayManager->getCurrentTick(),
        0,
        0,
        m_replayManager->getTotalTicks(),
        QVector<double>(),
        m_replayManager->isPlaying(),
        m_replayManager->getPlaybackSpeed(),
        true,
        QVector<double>(),
        0.0,
        false,
        PlaybackTimelineWidget::Playback,
        "cs2"
    );
}

void MainWindow::onDemoLoadFailed(const QString &error) {
    QMessageBox::critical(this, tr("Demo Load Failed"), error);
    m_statusLabel->setText("Load failed");
}

void MainWindow::onRoundSelected(const QString &matchId, int roundNum) {
    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("SELECT file_path, map_name FROM matches WHERE match_id = :match_id");
    query.bindValue(":match_id", matchId);
    
    if (query.exec() && query.next()) {
        QString filePath = query.value(0).toString();
        QString mapName = query.value(1).toString();
        QString basePath = AppPaths::extractedDataDir() + "/";

        QString extractedFolder = filePath;
        if (extractedFolder.endsWith(".dem")) {
            extractedFolder = extractedFolder.chopped(4); // remove .dem extension
        }
        QString perRoundPath = basePath + extractedFolder + QString("/round_%1.json").arg(roundNum);
        
        QFileInfo perRoundFile(perRoundPath);
        if (perRoundFile.exists()) {
            m_statusLabel->setText(QString("Loading Real Data: Round %1...").arg(roundNum));
            if (m_replayManager->loadDemo(perRoundPath)) {
                m_mapView->clearHeatmap();
                statusBar()->showMessage(QString("Loaded real demo data: Round %1 (%2 frames)")
                    .arg(roundNum).arg(m_replayManager->getTotalTicks()));
                return;
            }
        }

        if (!filePath.isEmpty() && filePath.endsWith(".json")) {
            QString absolutePath = basePath + filePath;
            m_statusLabel->setText(QString("Loading Round %1 of %2...").arg(roundNum).arg(matchId));
            if (m_replayManager->loadDemo(absolutePath)) {
                m_mapView->clearHeatmap();
                return;
            }
        }

        statusBar()->showMessage(QString("Round %1 data not found. Re-extract the demo or wait for extraction to finish.").arg(roundNum));
    }
}

void MainWindow::onRunAnalyticsRequested(const QString &matchId, const QVector<int> &rounds, const QString &side) {
    QString filePath = "";
    QString mapName = "";
    
    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("SELECT file_path, map_name FROM matches WHERE match_id = :match_id");
    query.bindValue(":match_id", matchId);
    
    if (query.exec() && query.next()) {
        filePath = query.value(0).toString();
        mapName = query.value(1).toString();
    }

    QString extractedFolder = filePath;
    if (extractedFolder.endsWith(".dem")) {
        extractedFolder = extractedFolder.chopped(4);
    }

    QString basePath = AppPaths::extractedDataDir() + "/";
    QStringList jsonPaths;
    for (int r : rounds) {
        jsonPaths.append(basePath + extractedFolder + QString("/round_%1.json").arg(r));
    }

    AnalyticsWorker *worker = new AnalyticsWorker(matchId, mapName, rounds, side, jsonPaths);
    
    connect(worker, &AnalyticsWorker::progressUpdated, this, &MainWindow::onAnalyticsProgress, Qt::QueuedConnection);
    connect(worker, &AnalyticsWorker::analyticsCompleted, this, &MainWindow::onAnalyticsCompleted, Qt::QueuedConnection);
    connect(worker, &AnalyticsWorker::analyticsFailed, this, &MainWindow::onAnalyticsFailed, Qt::QueuedConnection);
    
    statusBar()->showMessage("Computing background spatial density...");
    QThreadPool::globalInstance()->start(worker);
}

void MainWindow::onAnalyticsCompleted(const QVector<PlayerFrameData> &spatialPoints) {
    m_mapView->showHeatmap(spatialPoints, 1.0);
    statusBar()->showMessage(QString("Spatial Heatmap loaded: Plotted %1 event positions").arg(spatialPoints.size()));
}

void MainWindow::onAnalyticsProgress(int percent) {
    statusBar()->showMessage(QString("Running Spatial Analytics: %1%").arg(percent));
}

void MainWindow::onAnalyticsFailed(const QString &error) {
    QMessageBox::warning(this, tr("Analytics Failure"), error);
    statusBar()->showMessage("Spatial analytics failed.");
}

void MainWindow::onOverlaySettingsChanged(const OverlaySettings &settings) {
    m_mapView->setOverlaySettings(settings);
    // Redraw immediately so the user sees the change without scrubbing the timeline.
    // getCurrentFrame() always returns a valid (possibly empty) FrameData,
    // so this is safe even before a demo is loaded.
    m_mapView->updateGrenades(m_replayManager->getCurrentFrame());
}
