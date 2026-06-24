#include "VolumeMeterWidget.h"
#include <QPainter>
#include <QMouseEvent>

VolumeMeterWidget::VolumeMeterWidget(QWidget *parent)
    : QWidget(parent), m_volume(1.0), m_isMuted(false)
{
    setFixedSize(40, 30);
}

void VolumeMeterWidget::setVolume(double volume) {
    m_volume = std::max(0.0, std::min(1.0, volume));
    update();
}

void VolumeMeterWidget::setMuted(bool muted) {
    m_isMuted = muted;
    update();
}

void VolumeMeterWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    int w = width();
    int h = height();
    
    // Draw background
    painter.fillRect(0, 0, w, h, QColor(30, 30, 30));
    
    // Draw mute button or volume bars
    if (m_isMuted) {
        painter.setPen(QPen(QColor(200, 50, 50), 2));
        painter.drawLine(5, 5, w - 5, h - 5);
        painter.drawLine(w - 5, 5, 5, h - 5);
    } else {
        // Draw volume bars
        int barCount = 3;
        int barWidth = w / (barCount * 2);
        QColor barColor(100, 200, 100);
        
        for (int i = 0; i < barCount; ++i) {
            int barHeight = (i + 1) * (h / barCount);
            if (i / static_cast<double>(barCount) < m_volume) {
                painter.fillRect(5 + i * (barWidth * 2), h - barHeight, barWidth, barHeight, barColor);
            } else {
                painter.drawRect(5 + i * (barWidth * 2), h - barHeight, barWidth, barHeight);
            }
        }
    }
}

void VolumeMeterWidget::mousePressEvent(QMouseEvent *event) {
    Q_UNUSED(event);
    m_isMuted = !m_isMuted;
    emit muteToggled(m_isMuted);
    update();
}
