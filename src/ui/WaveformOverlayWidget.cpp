#include "WaveformOverlayWidget.h"
#include <QPainter>
#include <QRect>

WaveformOverlayWidget::WaveformOverlayWidget(QWidget *parent)
    : QWidget(parent), m_amplitude(1.0), m_isMuted(false)
{
    setMinimumHeight(38);
    setAttribute(Qt::WA_TranslucentBackground);
}

void WaveformOverlayWidget::setWaveformData(const QVector<double>& samples, double amplitude) {
    m_samples = samples;
    m_amplitude = amplitude;
    update();
}

void WaveformOverlayWidget::setMuted(bool muted) {
    m_isMuted = muted;
    update();
}

void WaveformOverlayWidget::paintEvent(QPaintEvent *event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    int width = this->width();
    int height = this->height();
    int midY = height / 2;
    
    if (m_isMuted) {
        painter.setPen(QPen(QColor(100, 100, 100, 100), 1));
    } else {
        painter.setPen(QPen(QColor(0, 200, 255, 150), 1));
    }
    
    // Draw waveform if we have samples
    if (!m_samples.isEmpty()) {
        int samplesPerPixel = m_samples.size() / width;
        if (samplesPerPixel < 1) samplesPerPixel = 1;
        
        for (int x = 0; x < width && x * samplesPerPixel < m_samples.size(); ++x) {
            double sample = m_samples[x * samplesPerPixel];
            int yOffset = static_cast<int>((sample * m_amplitude) * (height / 2.0));
            painter.drawLine(x, midY - yOffset, x, midY + yOffset);
        }
    } else {
        // Draw center line if no data
        painter.setPen(QPen(QColor(100, 100, 100, 50), 1));
        painter.drawLine(0, midY, width, midY);
    }
}
