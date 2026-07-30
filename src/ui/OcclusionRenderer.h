/*
 * OcclusionRenderer.h
 * ────────────────────
 * Qt rendering layer for the 2D Flashbang & Smoke Occlusion system.
 *
 * Responsibilities
 * ─────────────────
 *  • Given the per-tick flash/smoke data and pre-built MapGeometry,
 *    compute visibility polygons and draw them as QGraphicsItems.
 *
 *  • Flashbangs:  Filled with a radial white→transparent gradient
 *                 blended in additive/screen mode so it looks like light.
 *
 *  • Smokes:      Grey circle clipped to the smoke's own visibility polygon
 *                 so smoke stops at walls rather than bleeding into rooms.
 *
 * Usage (plug into existing MapGraphicsView::updateGrenades):
 * ─────────────────────────────────────────────────────────────
 *   // After clearing old items, call:
 *   m_occlusionRenderer->updateOcclusion(
 *       frame, currentMapName, scene);
 *
 * Decoupling
 * ───────────
 * OcclusionRenderer owns its own QGraphicsItem list; it does NOT touch
 * the m_smokeItems / m_flashItems vectors in MapGraphicsView.
 */

#ifndef OCCLUSION_RENDERER_H
#define OCCLUSION_RENDERER_H

#include <QGraphicsScene>
#include <QGraphicsPathItem>
#include <QVector>
#include <QString>

#include "VisibilityPolygon.h"
#include "../models/framedata.h"

// ── Flash occlusion parameters ────────────────────────────────────────────────

/** CS2 world units; equals the in-game detonation radius. */
static constexpr double kFlashRadiusWorldUnits = 800.0;

/** CS2 world units for the smoke cloud diameter. */
static constexpr double kSmokeRadiusWorldUnits = 144.0;

/** Z-value: occlusion layer sits between the map image (z=1) and players (z=20). */
static constexpr int kOcclusionZValue = 12;

// ─────────────────────────────────────────────────────────────────────────────

/**
 * OcclusionGraphicsItem
 *
 * A custom QGraphicsItem that owns a QPolygonF (the visibility polygon)
 * and paints a specific effect (flash or smoke) using that shape.
 *
 * Avoids the overhead of creating separate QPainterPath items every tick;
 * instead the same item is reused and its polygon updated.
 */
class OcclusionGraphicsItem : public QGraphicsItem {
public:
    enum class Effect { Flash, Smoke };

    OcclusionGraphicsItem(Effect effect, QGraphicsItem* parent = nullptr);

    /** Replace the current visibility polygon and recompute the bounding rect. */
    void setVisibilityPolygon(const QVector<QPointF>& poly,
                              const QPointF& origin,
                              double pixelRadius,
                              double alpha);   ///< 0.0–1.0

    QRectF boundingRect() const override;
    void   paint(QPainter* painter,
                 const QStyleOptionGraphicsItem* option,
                 QWidget* widget) override;

private:
    Effect          m_effect;
    QPolygonF       m_polygon;
    QPointF         m_origin;
    double          m_pixelRadius = 0.0;
    double          m_alpha       = 1.0;
    QRectF          m_bounds;
};

// ─────────────────────────────────────────────────────────────────────────────

/**
 * OcclusionRenderer
 *
 * Manages a pool of OcclusionGraphicsItems per tick and redraws the
 * flash/smoke occlusion layer efficiently.
 */
class OcclusionRenderer : public QObject {
    Q_OBJECT

public:
    explicit OcclusionRenderer(QGraphicsScene* scene, QObject* parent = nullptr);
    ~OcclusionRenderer();

    /**
     * Main entry point – call once per tick from MapGraphicsView::updateGrenades().
     *
     * @param frame         The current FrameData (contains smokes, flashes, tick).
     * @param mapName       Current map name (used to load geometry).
     */
    void updateOcclusion(const FrameData& frame, const QString& mapName);

    /**
     * Preload geometry for a map so it isn't rebuilt every tick.
     * Called by MapGraphicsView::updateMap() when the map changes.
     */
    void loadMap(const QString& mapName);

    /**
     * Validate a player's blind state against the flashbang visibility polygon.
     *
     * Returns true  if the player's radar position lies inside the polygon
     * AND their view angle faces the flash origin (dot-product > 0),
     * AND their flash_duration was > 0 in the tick data.
     *
     * This is the Part 4 sanity-check described in the specification.
     *
     * @param playerPos     Player position in radar pixels.
     * @param viewYawDeg    Player view yaw in degrees (CS2 convention).
     * @param flashOrigin   Flash detonation position in radar pixels.
     * @param polygon       Pre-computed visibility polygon for this flash.
     * @param flashDuration m_flFlashDuration from the player tick data (seconds).
     */
    static bool validateFlashBlind(
        const QPointF& playerPos,
        double          viewYawDeg,
        const QPointF& flashOrigin,
        const QVector<QPointF>& polygon,
        double flashDuration
    );

private:
    QGraphicsScene*               m_scene;
    MapGeometry                   m_geometry;
    QString                       m_currentMap;

    QVector<OcclusionGraphicsItem*> m_flashItems;
    QVector<OcclusionGraphicsItem*> m_smokeItems;

    /** Draw all active flashbangs using visibility-polygon-shaped gradients. */
    void drawFlashes(const QVector<FlashData>& flashes, int currentTick);

    /** Draw all active smokes clipped to their visibility polygons. */
    void drawSmokes(const QVector<SmokeData>& smokes);
};

#endif // OCCLUSION_RENDERER_H
