#ifndef TIMELINEWIDGET_H
#define TIMELINEWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QString>
#include <optional>

class CustomRangeSlider; 

class TimelineWidget : public QWidget {
    Q_OBJECT

public:
    explicit TimelineWidget(QWidget *parent = nullptr);
    ~TimelineWidget() = default;

    void updateData(
        double currentTick, 
        const QVector<double>& currentTickRange, 
        bool autoPlay, 
        double playbackSpeed, 
        double endTick, 
        std::optional<double> bombPlantedTick, 
        const QString& csVersion, 
        const QString& type // "default" or "range"
    );

signals:
    void playToggled(bool isPlaying);
    void speedToggled();
    void tickChanged(double newTick);
    void tickRangeChanged(double startTick, double endTick);

private slots:
    void onSliderPressed();
    void onSliderReleased();
    void onSliderMoved(int value);

private:
    void updateTimerDisplay(double currentTick, std::optional<double> bombPlantedTick, const QString& csVersion);

    QPushButton *m_playPauseBtn;
    QPushButton *m_speedBtn;
    
    QStackedWidget *m_sliderStack;
    QSlider *m_defaultSlider;
    CustomRangeSlider *m_rangeSlider; // Your custom double-handle slider
    
    QLabel *m_timerLabel;

    bool m_wasPlayingBeforeDrag;
};

#endif // TIMELINEWIDGET_H