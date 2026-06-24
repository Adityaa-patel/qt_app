
#include "HeatmapGraphicsItem.h"
#include "MapGraphicsView.h"
#include <QPainter>
#include <cmath>

HeatmapGraphicsItem::HeatmapGraphicsItem(QGraphicsItem *parent)
    : QGraphicsItem(parent), m_smoothing(1.0), m_isUpperView(true)
{
}

QRectF HeatmapGraphicsItem::boundingRect() const {
    return m_mapBounds;
}

void HeatmapGraphicsItem::updateData(const QVector<PlayerFrameData>& frames, double smoothing, bool isUpperView, const QRectF& mapBounds, const QString& mapName, const QImage& mapMask) {
    m_playerFrames = frames;
    m_smoothing = smoothing;
    m_isUpperView = isUpperView;
    m_mapBounds = mapBounds;
    m_mapName = mapName;

    int imgW = static_cast<int>(m_mapBounds.width());
    int imgH = static_cast<int>(m_mapBounds.height());

    if (imgW <= 0 || imgH <= 0) {
        update();
        return;
    }

    m_cachedImage = QImage(imgW, imgH, QImage::Format_ARGB32_Premultiplied);
    m_cachedImage.fill(Qt::transparent);

    QPainter painter(&m_cachedImage);
    painter.setRenderHint(QPainter::Antialiasing, false);

    // Transparent red/blue dots
    QColor tColor(229, 107, 63, 160);
    QColor ctColor(74, 144, 226, 160);

    for (const auto& frame : m_playerFrames) {
        QPointF pos = MapGraphicsView::mapToRadar(m_mapName, frame.x, frame.y);
        int px = static_cast<int>(pos.x() - m_mapBounds.x());
        int py = static_cast<int>(pos.y() - m_mapBounds.y());

        if (px >= 0 && px < imgW && py >= 0 && py < imgH) {
            // Drop points that fall onto the completely transparent part of the radar map
            if (!mapMask.isNull() && qAlpha(mapMask.pixel(px, py)) < 10) {
                continue;
            }

            if (frame.side == "T") {
                painter.fillRect(px - 1, py - 1, 3, 3, tColor);
            } else if (frame.side == "CT") {
                painter.fillRect(px - 1, py - 1, 3, 3, ctColor);
            }
        }
    }
    
    painter.end();
    update();
}

void HeatmapGraphicsItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) {
    Q_UNUSED(option);
    Q_UNUSED(widget);

    if (m_cachedImage.isNull()) return;

    painter->drawImage(m_mapBounds, m_cachedImage);
}