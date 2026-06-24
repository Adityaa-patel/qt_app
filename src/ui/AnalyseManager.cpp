#include "AnalyseManager.h"
#include <QDebug>

AnalyseManager::AnalyseManager(QWidget *parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);

    playbackTimer = new QTimer(this);
    connect(playbackTimer, &QTimer::timeout, this, &AnalyseManager::updatePlaybackFrame);
}

void AnalyseManager::updatePlaybackFrame() {
    if (!autoPlay) return;

    qint64 deltaTimeMs = elapsedTimer.restart();
    
    double tickRate = 64.0; 
    double tickDelta = (tickRate / 1000.0) * playbackSpeed * deltaTimeMs;

    currentTick += tickDelta;
    
    if (currentTick > maxTick) {
        currentTick = maxTick;
        togglePlayback(); 
    }

    processCurrentTickData();
    emit tickChanged(currentTick);
}

void AnalyseManager::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Space) {
        togglePlayback();
    } 
    else if (event->key() == Qt::Key_M) {
        changePlaybackSpeed(true);
    } 
    else if (event->key() == Qt::Key_N) {
        changePlaybackSpeed(false);
    } 
    else if (event->key() == Qt::Key_L) {
        toggleUpperView();
    }
    else if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Comma) {
        currentTick = std::max(0.0, currentTick - 640.0);
        processCurrentTickData();
        emit tickChanged(currentTick);
    }
    else if (event->key() == Qt::Key_Right || event->key() == Qt::Key_Period) {
        currentTick = std::min(maxTick, currentTick + 640.0);
        processCurrentTickData();
        emit tickChanged(currentTick);
    }
    else {
        QWidget::keyPressEvent(event);
    }
}

void AnalyseManager::togglePlayback() {
    autoPlay = !autoPlay;
    if (autoPlay) {
        elapsedTimer.start();
        playbackTimer->start(16); 
    } else {
        playbackTimer->stop();
    }
    emit playbackStateChanged(autoPlay);
}

void AnalyseManager::changePlaybackSpeed(bool faster) {
    QVector<double> speeds = {0.5, 1.0, 1.5, 2.0, 4.0, 8.0};
    int currentIndex = speeds.indexOf(playbackSpeed);
    
    int newIndex = faster ? currentIndex + 1 : currentIndex - 1;
    if (newIndex < 0 || newIndex >= speeds.size()) {
        newIndex = 0; 
    }
    
    playbackSpeed = speeds[newIndex];
    emit playbackSpeedChanged(playbackSpeed);
}

void AnalyseManager::toggleUpperView() {
    if (currentMapName == "de_vertigo" || currentMapName == "de_nuke") {
        upperView = !upperView;
        emit viewLayerChanged(upperView);
    }
}

void AnalyseManager::processCurrentTickData() {
    // This method processes frame data at the current tick
    // In a full implementation, this would:
    // 1. Query frame data from the replay buffer
    // 2. Extract player positions, grenades, effects, etc.
    // 3. Update graphics items on the map scene
    // 4. Render heatmaps if enabled
    
    // For now, this is a placeholder that can be extended
    // when integrated with ReplayManager
    int roundNum = 0;
    for (const auto& round : currentSides) {
        // Process round data
        // This would emit signals to update graphics
    }
}