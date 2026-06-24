#ifndef REPLAYOVERLAYITEM_H
#define REPLAYOVERLAYITEM_H

#include <QGraphicsItem>
#include <QVector>
#include <QMap>
#include <QColor>


struct DamageData {
    double startX, startY;
    double endX, endY;
};

class ReplayOverlayItem : public QGraphicsItem {
public:
    explicit ReplayOverlayItem(QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    void updateData(
        const QVector<PlayerFrameData>& frames,
        const QVector<DamageData>& bullets,
        const QMap<int, QColor>& colors,
        bool isUpperView
    );

private:
    QVector<PlayerFrameData> m_playerFrames;
    QVector<DamageData> m_bullets;
    QMap<int, QColor> m_colors;
    bool m_isUpperView;
};

#endif