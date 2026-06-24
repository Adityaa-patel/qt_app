#include "mainwindow.h"
#include "models/DatabaseManager.h"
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

    // Initialize SQLite metadata database
    QString dbPath = "/home/useryay/Projects/scrap/src_code/src/qt_app/tmp_folder/cs2_demoo.db";
    auto& dbManager = DatabaseManager::instance();
    if (dbManager.initialize(dbPath)) {
        // Fast: scan already-extracted JSON data immediately (instant)
        dbManager.scanExtractedData();
        m_filterWidget->updateMatchQuery();
        statusBar()->showMessage("Ready");

        // Background: kick off extraction for any NEW demos that haven't been processed yet
        m_extractionProcess = new QProcess(this);
        m_extractionProcess->setProgram("python3");
        m_extractionProcess->setArguments({
            "/home/useryay/Projects/scrap/src_code/src/qt_app/extract_demo.py",
            "/home/useryay/Projects/scrap/src_code/src/qt_app/demos",
            "/home/useryay/Projects/scrap/src_code/src/qt_app/extracted_match_data"
        });

        connect(m_extractionProcess, &QProcess::readyReadStandardOutput, this, [this]() {
            QString out = m_extractionProcess->readAllStandardOutput();
            QStringList lines = out.split('\n', Qt::SkipEmptyParts);
            if (!lines.isEmpty()) {
                statusBar()->showMessage("Extracting: " + lines.last().trimmed());
            }
        });

        connect(m_extractionProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                this, [this](int exitCode, QProcess::ExitStatus) {
            if (exitCode == 0) {
                // Re-scan to pick up newly extracted data
                DatabaseManager::instance().scanExtractedData();
                m_filterWidget->updateMatchQuery();
                statusBar()->showMessage("All demos processed");
            } else {
                statusBar()->showMessage("Demo extraction finished with errors");
            }
        });

        m_extractionProcess->start();
    } else {
        statusBar()->showMessage("Database initialization failed!");
    }
}

MainWindow::~MainWindow() {
    // Clear any pending analytics tasks so they don't block the exit
    QThreadPool::globalInstance()->clear();
    
    // Explicitly kill the python extraction process to prevent it from outliving the app or hanging the exit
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
    
    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(tr("&About"));
}

void MainWindow::createLayout() {
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(m_centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    // Base application style
    setStyleSheet("QMainWindow { background-color: #111115; } "
                  "QSplitter::handle { background-color: #2d2d37; width: 1px; } "
                  "QSplitter::handle:horizontal { width: 1px; } "
                  "QSplitter::handle:vertical { height: 1px; }");
    
    // Create main splitter: sidebar left, middle view (map+playback), info panels right
    m_mainSplitter = new QSplitter(Qt::Horizontal);
    
    // Filter sidebar widget (left side)
    m_filterWidget = new MatchesFilterWidget(m_centralWidget);
    m_mainSplitter->addWidget(m_filterWidget);
    
    // Middle container: Map View on top, Playback Timeline on bottom
    QWidget *middleWidget = new QWidget(m_centralWidget);
    QVBoxLayout *middleLayout = new QVBoxLayout(middleWidget);
    middleLayout->setContentsMargins(0, 0, 0, 0);
    middleLayout->setSpacing(0);
    
    m_mapView = new MapGraphicsView();
    middleLayout->addWidget(m_mapView, 1); // Map expands to fill space
    
    m_playbackTimeline = new PlaybackTimelineWidget();
    middleLayout->addWidget(m_playbackTimeline);
    
    m_mainSplitter->addWidget(middleWidget);
    
    // Right side panels (Player Info, Stats, Timeline)
    m_rightSplitter = new QSplitter(Qt::Vertical, m_centralWidget);
    
    m_infoTabWidget = new QTabWidget(m_rightSplitter);
    m_infoTabWidget->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #2d2d37; border-radius: 4px; }"
        "QTabBar::tab { background: #15151a; color: #a0a0a5; padding: 6px 12px; border-top-left-radius: 4px; border-top-right-radius: 4px; }"
        "QTabBar::tab:selected { background: #262631; color: #ffffff; }"
    );
    
    m_playerInfoWidget = new PlayerInfoWidget(m_infoTabWidget);
    m_matchStatsWidget = new MatchStatsWidget(m_infoTabWidget);
    
    m_infoTabWidget->addTab(m_playerInfoWidget, "Player Info");
    m_infoTabWidget->addTab(m_matchStatsWidget, "Match Stats");
    
    m_timelineWidget = new TimelineWidget(m_rightSplitter);
    
    m_rightSplitter->addWidget(m_infoTabWidget);
    m_rightSplitter->addWidget(m_timelineWidget);
    m_rightSplitter->setStretchFactor(0, 1);
    m_rightSplitter->setStretchFactor(1, 1);
    
    m_mainSplitter->addWidget(m_rightSplitter);
    
    m_mainSplitter->setStretchFactor(0, 1); // sidebar
    m_mainSplitter->setStretchFactor(1, 3); // middle layout (map + playback)
    m_mainSplitter->setStretchFactor(2, 1); // player info / timeline
    
    mainLayout->addWidget(m_mainSplitter, 1);
    
    // Status bar labels
    m_statusLabel = new QLabel("No demo loaded");
    m_tickLabel = new QLabel("Tick: 0");
    
    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_tickLabel);
    
    // Style the status bar to match the dark modern UI theme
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
            
    // Sidebar matches/rounds selections and analytical worker triggers
    connect(m_filterWidget, &MatchesFilterWidget::roundSelected,
            this, &MainWindow::onRoundSelected);
    connect(m_filterWidget, &MatchesFilterWidget::runAnalyticsRequested,
            this, &MainWindow::onRunAnalyticsRequested);

    connect(m_filterWidget, &MatchesFilterWidget::matchSelected, this, [this](const QString& matchId) {
        m_matchStatsWidget->loadMatchStats(matchId);
        
        QSqlQuery query(DatabaseManager::instance().database());
        query.prepare("SELECT map_name FROM matches WHERE match_id = :match_id");
        query.bindValue(":match_id", matchId);
        if (query.exec() && query.next()) {
            QString mapName = query.value(0).toString();
            m_mapView->updateMap(mapName, true, 0, 0, 1.0);
            m_mapView->clearHeatmap();
            m_mapView->clearPlayers();
            m_replayManager->pause();
        }
    });

    // Timeline playback controls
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
}

void MainWindow::onFrameUpdated(const FrameData &frame) {
    m_tickLabel->setText(QString("Tick: %1").arg(frame.tick));
    
    // Update player info widget with full frame data
    m_playerInfoWidget->updateData(frame);
    
    int animationDuration = m_replayManager->getCurrentDurationMs();
    m_mapView->updatePlayers(frame, animationDuration);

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
        QString basePath = "/home/useryay/Projects/scrap/src_code/src/qt_app/extracted_match_data/";

        // 1. Check for per-round extracted JSON (from demoparser2 extraction)
        //    Convention: extracted_match_data/<dem-basename>/round_N.json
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

        // 2. Fall back to single JSON file_path from database
        if (!filePath.isEmpty() && filePath.endsWith(".json")) {
            QString absolutePath = basePath + filePath;
            m_statusLabel->setText(QString("Loading Round %1 of %2...").arg(roundNum).arg(matchId));
            if (m_replayManager->loadDemo(absolutePath)) {
                m_mapView->clearHeatmap();
                return;
            }
        }

        // 3. Fallback: generate simulated replay
        m_replayManager->generateSimulatedDemo(matchId, mapName, roundNum);
        m_mapView->clearHeatmap();
        statusBar()->showMessage(QString("Loaded simulated replay for %1 (Round %2)").arg(matchId).arg(roundNum));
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

    QString basePath = "/home/useryay/Projects/scrap/src_code/src/qt_app/extracted_match_data/";
    QStringList jsonPaths;
    for (int r : rounds) {
        jsonPaths.append(basePath + extractedFolder + QString("/round_%1.json").arg(r));
    }

    // Spawn task run in background QThreadPool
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
