#include "PlaybackTimelineWidget.h"
#include <QIcon>
#include <QStyle>
#include <cmath>

PlaybackTimelineWidget::PlaybackTimelineWidget(QWidget *parent) 
    : QWidget(parent), m_wasPlayingBeforeDrag(false) 
{
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 5, 10, 5);

    // 1. Speed Button (Hidden by default, shown in wideLayout)
    m_speedBtn = new QPushButton("1.0x", this);
    m_speedBtn->setToolTip("Playback speed");
    m_speedBtn->setFixedSize(45, 30);
    m_speedBtn->setCursor(Qt::PointingHandCursor);
    m_speedBtn->setStyleSheet(
        "QPushButton { "
        "  border: none; "
        "  border-radius: 15px; "
        "  color: #a0a0a5; "
        "  background: transparent; "
        "  font-weight: bold; "
        "  font-size: 12px; "
        "}"
        "QPushButton:hover { background: #262631; color: white; }"
        "QPushButton:pressed { background: #3e3e4f; color: white; }"
    );
    connect(m_speedBtn, &QPushButton::clicked, this, &PlaybackTimelineWidget::speedToggled);
    mainLayout->addWidget(m_speedBtn);

    // 2. Play/Pause Button
    m_playPauseBtn = new QPushButton(this);
    m_playPauseBtn->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    m_playPauseBtn->setFixedSize(36, 36);
    m_playPauseBtn->setCursor(Qt::PointingHandCursor);
    m_playPauseBtn->setStyleSheet(
        "QPushButton { "
        "  border: none; "
        "  border-radius: 18px; " // Fully circular
        "  background: transparent; "
        "}"
        "QPushButton:hover { background: #262631; }"
        "QPushButton:pressed { background: #3e3e4f; }"
        "QPushButton:disabled { background: transparent; }"
    );
    connect(m_playPauseBtn, &QPushButton::clicked, this, [this]() {
        emit playToggled(!m_isPlayingState); 
    });
    mainLayout->addWidget(m_playPauseBtn);

    // 3. Central Slider Stack (Swaps between Playback + Waveform vs. Recording Range)
    m_modeStack = new QStackedWidget(this);

    // --- 3A. Playback Container (Slider on top of Waveform) ---
    m_playbackContainer = new QWidget(this);
    QStackedLayout *playbackOverlayLayout = new QStackedLayout(m_playbackContainer);
    playbackOverlayLayout->setStackingMode(QStackedLayout::StackAll); // CRITICAL: Allows widgets to overlap!

    m_waveformOverlay = new WaveformOverlayWidget(this); // Custom widget to draw audio peaks
    
    m_playbackSlider = new QSlider(Qt::Horizontal, this);
    m_playbackSlider->setStyleSheet(
        "QSlider::groove:horizontal { background: transparent; height: 38px; }"
        "QSlider::handle:horizontal { background: #17a2b8; width: 4px; margin: 0; }"
    );
    connect(m_playbackSlider, &QSlider::sliderPressed, this, &PlaybackTimelineWidget::onSliderPressed);
    connect(m_playbackSlider, &QSlider::sliderReleased, this, &PlaybackTimelineWidget::onSliderReleased);
    connect(m_playbackSlider, &QSlider::valueChanged, this, &PlaybackTimelineWidget::onSliderMoved);

    playbackOverlayLayout->addWidget(m_playbackSlider);    // Top
    playbackOverlayLayout->addWidget(m_waveformOverlay); // Bottom

    // --- 3B. Recording Container ---
    // Assuming CustomRangeSlider is a QWidget drawing two red handles
    m_recordingSlider = new CustomRangeSlider(Qt::Horizontal, this); 
    // connect(m_recordingSlider, &CustomRangeSlider::rangeChanged, this, &PlaybackTimelineWidget::recordingRangeChanged);

    m_modeStack->addWidget(m_playbackContainer);
    m_modeStack->addWidget(m_recordingSlider);
    
    mainLayout->addWidget(m_modeStack, 1); // Stretch factor 1

    // 4. Volume Meter
    m_volumeMeter = new VolumeMeterWidget(this); // Custom widget
    connect(m_volumeMeter, &VolumeMeterWidget::muteToggled, this, &PlaybackTimelineWidget::voiceMutedToggled);
    mainLayout->addWidget(m_volumeMeter);

    // 5. Timer
    m_timerLabel = new QLabel("0:00", this);
    m_timerLabel->setStyleSheet("font-family: monospace; font-size: 16px; font-weight: bold; color: white;");
    m_timerLabel->setFixedWidth(60);
    m_timerLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    mainLayout->addWidget(m_timerLabel);
}

void PlaybackTimelineWidget::updateData(
    double currentTick, double startTick, double roundStartTick, double endTick,
    const QVector<double>& recordingRange, bool autoPlay, double playbackSpeed, 
    bool wideLayout, const QVector<double>& voiceWaveform, double voiceAmplitude,
    bool voiceMuted, Mode mode, const QString& csVersion)
{
    m_isPlayingState = autoPlay;
    m_playbackSlider->blockSignals(true);

    // Update Buttons
    m_speedBtn->setVisible(wideLayout);
    m_speedBtn->setText(QString("%1x").arg(playbackSpeed));
    m_playPauseBtn->setIcon(style()->standardIcon(autoPlay ? QStyle::SP_MediaPause : QStyle::SP_MediaPlay));
    m_playPauseBtn->setEnabled(mode != Recording); // Disabled in recording mode based on your React code

    // Update Mode Stack
    if (mode == Playback) {
        m_modeStack->setCurrentWidget(m_playbackContainer);
        m_playbackSlider->setRange(startTick, endTick);
        m_playbackSlider->setValue(currentTick);
        
        // Update Waveform Data
        if (!voiceWaveform.isEmpty()) {
            double normalizedFreezetime = (startTick < roundStartTick) ? 
                (roundStartTick - startTick) / (endTick - startTick) : -1.0;
            
            m_waveformOverlay->setWaveformData(voiceWaveform, normalizedFreezetime);
            m_waveformOverlay->setVisible(true);
        } else {
            m_waveformOverlay->setVisible(false);
        }
    } else if (mode == Recording) {
        m_modeStack->setCurrentWidget(m_recordingSlider);
        // Update your custom recording slider with min, max, and handles
        // m_recordingSlider->setLimits(startTick, endTick);
        // m_recordingSlider->setRange(recordingRange[0], recordingRange[1]);
    }

    // Update Audio Meter
    m_volumeMeter->setVolume(voiceAmplitude);
    m_volumeMeter->setMuted(voiceMuted);

    // Update Timer
    updateTimerDisplay(currentTick, roundStartTick, -1.0 /* pass bombPlantTick if available */, csVersion);

    m_playbackSlider->blockSignals(false);
}

void PlaybackTimelineWidget::onSliderPressed() {
    m_wasPlayingBeforeDrag = true; 
    emit playToggled(false); // Pause while dragging
}

void PlaybackTimelineWidget::onSliderMoved(int value) {
    emit tickChanged(static_cast<double>(value));
}

void PlaybackTimelineWidget::onSliderReleased() {
    if (m_wasPlayingBeforeDrag) {
        emit playToggled(true); 
    }
}

void PlaybackTimelineWidget::updateTimerDisplay(double currentTick, double roundStartTick, double bombPlantedTick, const QString& csVersion) {
    double tickRate = (csVersion == "cs2") ? 64.0 : 128.0;
    
    double activeStart = (roundStartTick > 0) ? roundStartTick : 0.0;
    int totalSeconds = static_cast<int>((currentTick - activeStart) / tickRate);
    
    // Quick absolute value formatting for negative (freezetime) seconds
    QString sign = (totalSeconds < 0) ? "-" : "";
    totalSeconds = std::abs(totalSeconds);
    
    int m = totalSeconds / 60;
    int s = totalSeconds % 60;
    
    m_timerLabel->setText(QString("%1%2:%3").arg(sign).arg(m).arg(s, 2, 10, QChar('0')));
}