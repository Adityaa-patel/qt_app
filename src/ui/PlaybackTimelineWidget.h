#ifndef PLAYBACKTIMELINEWIDGET_H
#define PLAYBACKTIMELINEWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QStackedWidget>
#include <QStackedLayout>
#include <QHBoxLayout>
#include <QVector>
#include "CustomRangeSlider.h"
#include "VolumeMeterWidget.h"
#include "WaveformOverlayWidget.h" 

class PlaybackTimelineWidget : public QWidget {
    Q_OBJECT

public:
    explicit PlaybackTimelineWidget(QWidget *parent = nullptr);
    ~PlaybackTimelineWidget() = default;

    enum Mode { Playback, Recording };

    // The data pipeline replacing your React props
    void updateData(
        double currentTick, 
        double startTick,
        double roundStartTick,
        double endTick,
        const QVector<double>& recordingRange,
        bool autoPlay, 
        double playbackSpeed, 
        bool wideLayout,
        const QVector<double>& voiceWaveform,
        double voiceAmplitude,
        bool voiceMuted,
        Mode mode,
        const QString& csVersion
    );

signals:
    // Replacing the React callback props
    void playToggled(bool isPlaying);
    void speedToggled();
    void tickChanged(double newTick);
    void recordingRangeChanged(double start, double end);
    void voiceMutedToggled(bool isMuted);

private slots:
    void onSliderPressed();
    void onSliderReleased();
    void onSliderMoved(int value);

private:
    void updateTimerDisplay(double currentTick, double roundStartTick, double bombPlantedTick, const QString& csVersion);

    // UI Elements
    QPushButton *m_speedBtn;
    QPushButton *m_playPauseBtn;
    
    QStackedWidget *m_modeStack;
    
    // Playback Mode specific elements
    QWidget *m_playbackContainer;
    QSlider *m_playbackSlider;
    WaveformOverlayWidget *m_waveformOverlay;

    // Recording Mode specific elements
    CustomRangeSlider *m_recordingSlider; 
    
    VolumeMeterWidget *m_volumeMeter;
    QLabel *m_timerLabel;

    bool m_wasPlayingBeforeDrag;
    bool m_isPlayingState;
};

#endif // PLAYBACKTIMELINEWIDGET_H