#ifndef WAVEFORMOVERLAYWIDGET_H
#define WAVEFORMOVERLAYWIDGET_H

#include <QWidget>
#include <QVector>
#include <QPainterPath>

class WaveformOverlayWidget : public QWidget {
    Q_OBJECT

public:
    explicit WaveformOverlayWidget(QWidget *parent = nullptr);
    
    void setWaveformData(const QVector<double>& samples, double amplitude = 1.0);
    void setMuted(bool muted);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<double> m_samples;
    double m_amplitude;
    bool m_isMuted;
};

#endif // WAVEFORMOVERLAYWIDGET_H
