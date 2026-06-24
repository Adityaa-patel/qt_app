#ifndef HEATMAPGRAPHICSITEM_H
#define HEATMAPGRAPHICSITEM_H

#include <QGraphicsItem>
#include <QVector>
#include <QImage>
#include "../models/framedata.h"

class HeatmapGraphicsItem : public QGraphicsItem {
public:
    explicit HeatmapGraphicsItem(QGraphicsItem *parent = nullptr);
    ~HeatmapGraphicsItem() = default;

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    void updateData(const QVector<PlayerFrameData>& frames, double smoothing, bool isUpperView, const QRectF& mapBounds, const QString& mapName, const QImage& mapMask);

private:
    QVector<PlayerFrameData> m_playerFrames;
    double m_smoothing;
    bool m_isUpperView;
    QRectF m_mapBounds;
    QString m_mapName;

    QImage m_cachedImage; // Pre-rendered heatmap image for fast paint()
};

#endif // HEATMAPGRAPHICSITEM_H
