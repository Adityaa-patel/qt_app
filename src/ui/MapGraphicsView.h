#ifndef MAPGRAPHICSVIEW_H
#define MAPGRAPHICSVIEW_H

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QString>
#include <QVector>
#include <QMap>
#include <QImage>
#include <QWheelEvent>
#include <QMouseEvent>
#include "../models/framedata.h"
#include "OcclusionRenderer.h"
#include "OverlaySettings.h"

class HeatmapGraphicsItem;
class PlayerGraphicsItem;

class MapGraphicsView : public QGraphicsView {
    Q_OBJECT

public:
    explicit MapGraphicsView(QWidget *parent = nullptr);
    ~MapGraphicsView() = default;

    void updateMap(const QString& mapName, bool isUpperView, double offsetX, double offsetY, double zoom);
    void updatePlayers(const FrameData &frame, int animationDurationMs = 125);
    static QPointF mapToRadar(const QString &mapName, double worldX, double worldY);
    
    void showHeatmap(const QVector<PlayerFrameData>& points, double smoothing = 1.0);
    void clearHeatmap();
    void clearPlayers();
    void updateGrenades(const FrameData &frame);

    /** Apply new overlay visibility flags — takes effect on the next updateGrenades / updatePlayers call. */
    void setOverlaySettings(const OverlaySettings& settings);

signals:
    void playerClicked(qint64 steamID);

protected:
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QGraphicsScene *scene;
    QGraphicsPixmapItem *lowerMapItem;
    QGraphicsPixmapItem *upperMapItem;
    HeatmapGraphicsItem *heatmapItem;
    
    QMap<qint64, PlayerGraphicsItem*> m_playerItems;
    
    // Grenade overlay items
    QVector<QGraphicsEllipseItem*> m_smokeItems;
    QVector<QGraphicsEllipseItem*> m_fireItems;
    QVector<QGraphicsEllipseItem*> m_nadeItems;
    QVector<QGraphicsEllipseItem*> m_flashItems;
    QVector<QGraphicsPathItem*> m_trajectoryItems;
    
    QString currentMapName;
    bool currentIsUpperView;
    QImage m_mapMask;

    // Occlusion system
    OcclusionRenderer* m_occlusionRenderer = nullptr;

    // Overlay visibility settings
    OverlaySettings m_overlaySettings;

    double getAimLineLength(const QPointF& startPos, double angleRad);

    bool m_isDragging = false;
    bool m_initialTransformApplied = false;
    QPoint m_lastMousePos;
    double m_zoomFactor = 1.0;
};

#endif // MAPGRAPHICSVIEW_H