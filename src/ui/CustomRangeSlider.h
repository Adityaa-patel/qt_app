#ifndef CUSTOMRANGESLIDER_H
#define CUSTOMRANGESLIDER_H

#include <QWidget>
#include <Qt>

class CustomRangeSlider : public QWidget {
    Q_OBJECT

public:
    explicit CustomRangeSlider(Qt::Orientation orientation, QWidget *parent = nullptr);
    
    void setRange(int minimum, int maximum);
    void setValues(int start, int end);
    
    int startValue() const { return m_startValue; }
    int endValue() const { return m_endValue; }

signals:
    void rangeChanged(int start, int end);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int positionToValue(int pos) const;
    int valueToPosition(int value) const;
    
    Qt::Orientation m_orientation;
    int m_minimum;
    int m_maximum;
    int m_startValue;
    int m_endValue;
    
    int m_draggingHandle; // 0=none, 1=start, 2=end
    int m_handleWidth;
};

#endif // CUSTOMRANGESLIDER_H
