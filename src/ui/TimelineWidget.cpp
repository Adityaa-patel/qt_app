#include "TimelineWidget.h"
#include <cmath>

#include "CustomRangeSlider.h" 

TimelineWidget::TimelineWidget(QWidget *parent) 
    : QWidget(parent), m_wasPlayingBeforeDrag(false) 
{
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 5, 10, 5);
    mainLayout->setSpacing(10);

    m_playPauseBtn = new QPushButton(this);
    m_playPauseBtn->setFixedSize(40, 40);
    m_playPauseBtn->setStyleSheet(
        "QPushButton { "
        "  border: none; "
        "  border-radius: 20px; "
        "  background: transparent; "
        "}"
        "QPushButton:hover { background: #262631; }"
        "QPushButton:pressed { background: #3e3e4f; }"
    );
    connect(m_playPauseBtn, &QPushButton::clicked, this, [this]() {
        emit playToggled(true); // Manager will invert its current state
    });
    mainLayout->addWidget(m_playPauseBtn);

    m_speedBtn = new QPushButton("x1.0", this);
    m_speedBtn->setFixedSize(60, 40);
    m_speedBtn->setStyleSheet(
        "QPushButton { "
        "  border: none; "
        "  border-radius: 20px; "
        "  color: #a0a0a5; "
        "  background: transparent; "
        "  font-weight: bold; "
        "  font-size: 12px; "
        "}"
        "QPushButton:hover { background: #262631; color: white; }"
        "QPushButton:pressed { background: #3e3e4f; color: white; }"
    );
    connect(m_speedBtn, &QPushButton::clicked, this, &TimelineWidget::speedToggled);
    mainLayout->addWidget(m_speedBtn);

    m_sliderStack = new QStackedWidget(this);
    
    m_defaultSlider = new QSlider(Qt::Horizontal, this);
    m_defaultSlider->setStyleSheet("QSlider::handle:horizontal { background: #0078d7; width: 15px; margin: -5px 0; border-radius: 7px; }");
    
    connect(m_defaultSlider, &QSlider::sliderPressed, this, &TimelineWidget::onSliderPressed);
    connect(m_defaultSlider, &QSlider::sliderReleased, this, &TimelineWidget::onSliderReleased);
    connect(m_defaultSlider, &QSlider::valueChanged, this, &TimelineWidget::onSliderMoved);

    m_rangeSlider = new CustomRangeSlider(Qt::Horizontal, this);

    m_sliderStack->addWidget(m_defaultSlider);
    m_sliderStack->addWidget(m_rangeSlider);
    
    mainLayout->addWidget(m_sliderStack, 1); // '1' sets the stretch factor so the slider takes up the remaining space

    m_timerLabel = new QLabel("0:00", this);
    m_timerLabel->setStyleSheet("font-family: monospace; font-size: 16px; font-weight: bold; color: white;");
    m_timerLabel->setFixedWidth(60);
    m_timerLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    mainLayout->addWidget(m_timerLabel);
    
    setStyleSheet("TimelineWidget { background-color: #15151a; }");
}

void TimelineWidget::updateData(
    double currentTick, 
    const QVector<double>& currentTickRange, 
    bool autoPlay, 
    double playbackSpeed, 
    double endTick, 
    std::optional<double> bombPlantedTick, 
    const QString& csVersion, 
    const QString& type) 
{
    m_defaultSlider->blockSignals(true);

    m_playPauseBtn->setIcon(QIcon(autoPlay ? ":/icons/pause.png" : ":/icons/play.png"));
    m_speedBtn->setText(QString("x%1").arg(playbackSpeed));

    m_defaultSlider->setRange(0, static_cast<int>(endTick));
    m_defaultSlider->setValue(static_cast<int>(currentTick));

    if (type == "range") {
        m_sliderStack->setCurrentWidget(m_rangeSlider);
    } else {
        m_sliderStack->setCurrentWidget(m_defaultSlider);
    }

    updateTimerDisplay(currentTick, bombPlantedTick, csVersion);

    m_defaultSlider->blockSignals(false);
}

void TimelineWidget::onSliderPressed() {
    m_wasPlayingBeforeDrag = true; // Ask manager if playing, or track via state
    emit playToggled(false); // Force pause while scrubbing
}

void TimelineWidget::onSliderMoved(int value) {
    emit tickChanged(static_cast<double>(value));
}

void TimelineWidget::onSliderReleased() {
    if (m_wasPlayingBeforeDrag) {
        emit playToggled(true); // Resume play if it was playing before
    }
}

void TimelineWidget::updateTimerDisplay(double currentTick, std::optional<double> bombPlantedTick, const QString& csVersion) {
    double tickRate = (csVersion == "cs2") ? 64.0 : 128.0;
    
    if (bombPlantedTick.has_value() && currentTick >= bombPlantedTick.value()) {
        double bombTicksLeft = (40.0 * tickRate) - (currentTick - bombPlantedTick.value());
        double secondsLeft = std::max(0.0, bombTicksLeft / tickRate);
        
        m_timerLabel->setText(QString::number(secondsLeft, 'f', 1));
        m_timerLabel->setStyleSheet("font-family: monospace; font-size: 16px; font-weight: bold; color: #ff4444;"); // Red countdown
    } else {
        int totalSeconds = static_cast<int>(currentTick / tickRate);
        int m = totalSeconds / 60;
        int s = totalSeconds % 60;
        
        m_timerLabel->setText(QString("%1:%2").arg(m).arg(s, 2, 10, QChar('0')));
        m_timerLabel->setStyleSheet("font-family: monospace; font-size: 16px; font-weight: bold; color: white;");
    }
}