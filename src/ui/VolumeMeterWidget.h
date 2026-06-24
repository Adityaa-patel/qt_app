#ifndef VOLUMEMETERWIDGET_H
#define VOLUMEMETERWIDGET_H

#include <QWidget>

class VolumeMeterWidget : public QWidget {
    Q_OBJECT

public:
    explicit VolumeMeterWidget(QWidget *parent = nullptr);
    
    void setVolume(double volume); // 0.0 to 1.0
    void setMuted(bool muted);
    bool isMuted() const { return m_isMuted; }

signals:
    void muteToggled(bool isMuted);
    void volumeChanged(double volume);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    double m_volume;
    bool m_isMuted;
};

#endif // VOLUMEMETERWIDGET_H
