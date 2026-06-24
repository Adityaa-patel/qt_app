#include "CustomRangeSlider.h"
#include <QPainter>
#include <QMouseEvent>
#include <QRect>
#include <cmath>

CustomRangeSlider::CustomRangeSlider(Qt::Orientation orientation, QWidget *parent)
    : QWidget(parent), m_orientation(orientation), m_minimum(0), m_maximum(100),
      m_startValue(0), m_endValue(50), m_draggingHandle(0), m_handleWidth(12)
{
    setMinimumHeight(38);
    setMouseTracking(true);
}

void CustomRangeSlider::setRange(int minimum, int maximum) {
    m_minimum = minimum;
    m_maximum = maximum;
    update();
}

void CustomRangeSlider::setValues(int start, int end) {
    m_startValue = std::max(m_minimum, std::min(start, m_maximum));
    m_endValue = std::max(m_startValue, std::min(end, m_maximum));
    update();
}

int CustomRangeSlider::positionToValue(int pos) const {
    if (m_orientation == Qt::Horizontal) {
        int range = this->width();
        double ratio = static_cast<double>(pos) / range;
        return m_minimum + static_cast<int>(ratio * (m_maximum - m_minimum));
    }
    return m_minimum;
}

int CustomRangeSlider::valueToPosition(int value) const {
    if (m_orientation == Qt::Horizontal) {
        int range = this->width();
        double ratio = static_cast<double>(value - m_minimum) / (m_maximum - m_minimum);
        return static_cast<int>(ratio * range);
    }
    return 0;
}

void CustomRangeSlider::paintEvent(QPaintEvent *event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    int height = this->height();
    int midY = height / 2;
    int trackHeight = 4;
    
    // Draw track background
    painter.fillRect(0, midY - trackHeight / 2, this->width(), trackHeight, QColor(80, 80, 80));
    
    // Draw active range
    int startPos = valueToPosition(m_startValue);
    int endPos = valueToPosition(m_endValue);
    painter.fillRect(startPos, midY - trackHeight / 2, endPos - startPos, trackHeight, QColor(255, 100, 100));
    
    // Draw start handle
    QRect startHandle(startPos - m_handleWidth / 2, midY - 8, m_handleWidth, 16);
    painter.fillRect(startHandle, QColor(255, 50, 50));
    painter.drawRect(startHandle);
    
    // Draw end handle
    QRect endHandle(endPos - m_handleWidth / 2, midY - 8, m_handleWidth, 16);
    painter.fillRect(endHandle, QColor(255, 50, 50));
    painter.drawRect(endHandle);
}

void CustomRangeSlider::mousePressEvent(QMouseEvent *event) {
    int pos = event->pos().x();
    int startPos = valueToPosition(m_startValue);
    int endPos = valueToPosition(m_endValue);
    
    if (std::abs(pos - startPos) < m_handleWidth) {
        m_draggingHandle = 1;
    } else if (std::abs(pos - endPos) < m_handleWidth) {
        m_draggingHandle = 2;
    }
}

void CustomRangeSlider::mouseMoveEvent(QMouseEvent *event) {
    if (m_draggingHandle == 1) {
        int newVal = positionToValue(event->pos().x());
        if (newVal <= m_endValue) {
            m_startValue = newVal;
            update();
        }
    } else if (m_draggingHandle == 2) {
        int newVal = positionToValue(event->pos().x());
        if (newVal >= m_startValue) {
            m_endValue = newVal;
            update();
        }
    }
}

void CustomRangeSlider::mouseReleaseEvent(QMouseEvent *event) {
    Q_UNUSED(event);
    if (m_draggingHandle != 0) {
        emit rangeChanged(m_startValue, m_endValue);
    }
    m_draggingHandle = 0;
}
