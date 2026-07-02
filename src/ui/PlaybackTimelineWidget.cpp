#include "PlaybackTimelineWidget.h"
#include <QIcon>
#include <QStyle>
#include <cmath>
#include <QEvent>
#include <QMouseEvent>

PlaybackTimelineWidget::PlaybackTimelineWidget(QWidget *parent) 
    : QWidget(parent), m_wasPlayingBeforeDrag(false) 
{
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 5, 10, 5);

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

    m_modeStack = new QStackedWidget(this);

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
    m_playbackSlider->installEventFilter(this);

    playbackOverlayLayout->addWidget(m_playbackSlider);    // Top
    playbackOverlayLayout->addWidget(m_waveformOverlay); // Bottom

    m_recordingSlider = new CustomRangeSlider(Qt::Horizontal, this); 

    m_modeStack->addWidget(m_playbackContainer);
    m_modeStack->addWidget(m_recordingSlider);
    
    mainLayout->addWidget(m_modeStack, 1); // Stretch factor 1

    m_volumeMeter = new VolumeMeterWidget(this); // Custom widget
    connect(m_volumeMeter, &VolumeMeterWidget::muteToggled, this, &PlaybackTimelineWidget::voiceMutedToggled);
    mainLayout->addWidget(m_volumeMeter);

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

    m_speedBtn->setVisible(wideLayout);
    m_speedBtn->setText(QString("%1x").arg(playbackSpeed));
    m_playPauseBtn->setIcon(style()->standardIcon(autoPlay ? QStyle::SP_MediaPause : QStyle::SP_MediaPlay));
    m_playPauseBtn->setEnabled(mode != Recording); // Disabled in recording mode based on your React code

    if (mode == Playback) {
        m_modeStack->setCurrentWidget(m_playbackContainer);
        m_playbackSlider->setRange(startTick, endTick);
        m_playbackSlider->setValue(currentTick);
        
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
    }

    m_volumeMeter->setVolume(voiceAmplitude);
    m_volumeMeter->setMuted(voiceMuted);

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

bool PlaybackTimelineWidget::eventFilter(QObject *obj, QEvent *event) {
    if (obj == m_playbackSlider && event->type() == QEvent::MouseButtonPress) {
        QMouseEvent *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
            double range = m_playbackSlider->maximum() - m_playbackSlider->minimum();
            double pos = (double)mouseEvent->pos().x() / m_playbackSlider->width();
            int newVal = m_playbackSlider->minimum() + (int)(pos * range);
            
            // Jump to the clicked position
            m_playbackSlider->setValue(newVal);
            // We handled the click for jumping, but we still want the slider to be drag-able.
            // Letting it fall through works, or we can just return true here but it might break dragging.
            // A better way is using QStyle, but pos mapping is fine for QSlider::groove that spans the whole width.
        }
    }
    return QWidget::eventFilter(obj, event);
}

void PlaybackTimelineWidget::updateTimerDisplay(double currentTick, double roundStartTick, double bombPlantedTick, const QString& csVersion) {
    double tickRate = (csVersion == "cs2") ? 64.0 : 128.0;
    
    double activeStart = (roundStartTick > 0) ? roundStartTick : 0.0;
    int totalSeconds = static_cast<int>((currentTick - activeStart) / tickRate);
    
    QString sign = (totalSeconds < 0) ? "-" : "";
    totalSeconds = std::abs(totalSeconds);
    
    int m = totalSeconds / 60;
    int s = totalSeconds % 60;
    
    m_timerLabel->setText(QString("%1%2:%3").arg(sign).arg(m).arg(s, 2, 10, QChar('0')));
}