/*
 * OcclusionRenderer.cpp
 * ──────────────────────
 * Implements the Qt rendering for the 2D Flashbang & Smoke occlusion system.
 *
 * Rendering strategy
 * ───────────────────
 *  Flash  → visibility polygon filled with a radial gradient
 *            (solid white at origin → alpha 0 at the flash radius).
 *            CompositionMode_Screen makes it accumulate like real light.
 *
 *  Smoke  → solid grey circle, but the painter path is clipped to the
 *            visibility polygon so smoke cannot bleed through walls.
 *
 * Stale-item fix (rev 2)
 * ───────────────────────
 *  We no longer pool / hide items.  Every updateOcclusion() call deletes
 *  the previous frame's items and creates fresh ones.  This is identical to
 *  the pattern used by MapGraphicsView for smoke/flash ellipses, and it
 *  completely eliminates ghost-item artefacts.
 *
 * Destructor fix (rev 2)
 * ───────────────────────
 *  Guard scene-pointer before calling removeItem().  If the QGraphicsScene
 *  is destroyed before this object (e.g. during application shutdown), items
 *  already have a null scene pointer; calling removeItem() on them used to
 *  crash with: "item's scene (0x0) is different from this scene".
 */

#include "OcclusionRenderer.h"

#include <QPainter>
#include <QRadialGradient>
#include <QPainterPath>
#include <QStyleOptionGraphicsItem>
#include <cmath>
#include <algorithm>

// ─── OcclusionGraphicsItem ────────────────────────────────────────────────────

OcclusionGraphicsItem::OcclusionGraphicsItem(Effect effect, QGraphicsItem* parent)
    : QGraphicsItem(parent), m_effect(effect)
{
    setFlag(QGraphicsItem::ItemIsSelectable, false);
    setFlag(QGraphicsItem::ItemIsMovable,    false);
}

void OcclusionGraphicsItem::setVisibilityPolygon(
    const QVector<QPointF>& poly,
    const QPointF& origin,
    double pixelRadius,
    double alpha)
{
    prepareGeometryChange();
    m_polygon     = QPolygonF(poly);
    m_origin      = origin;
    m_pixelRadius = pixelRadius;
    m_alpha       = std::clamp(alpha, 0.0, 1.0);

    QRectF polyBounds = m_polygon.boundingRect();
    QRectF circleBounds(
        origin.x() - pixelRadius, origin.y() - pixelRadius,
        pixelRadius * 2.0,         pixelRadius * 2.0);
    m_bounds = polyBounds.united(circleBounds).adjusted(-2, -2, 2, 2);
}

QRectF OcclusionGraphicsItem::boundingRect() const
{
    return m_bounds;
}

void OcclusionGraphicsItem::paint(
    QPainter* painter,
    const QStyleOptionGraphicsItem* /*option*/,
    QWidget* /*widget*/)
{
    if (m_polygon.isEmpty() || m_alpha <= 0.0 || m_pixelRadius <= 0.0) return;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QPainterPath clipPath;
    clipPath.addPolygon(m_polygon);
    clipPath.closeSubpath();
    painter->setClipPath(clipPath, Qt::IntersectClip);

    if (m_effect == Effect::Flash) {
        painter->setCompositionMode(QPainter::CompositionMode_Screen);

        QRadialGradient grad(m_origin, m_pixelRadius);
        grad.setColorAt(0.00, QColor(255, 255, 255, static_cast<int>(255 * m_alpha)));
        grad.setColorAt(0.60, QColor(220, 230, 255, static_cast<int>(180 * m_alpha)));
        grad.setColorAt(1.00, QColor(255, 255, 255, 0));

        painter->setPen(Qt::NoPen);
        painter->setBrush(grad);
        painter->drawPolygon(m_polygon);

    } else { // Smoke
        painter->setCompositionMode(QPainter::CompositionMode_SourceOver);

        QRadialGradient grad(m_origin, m_pixelRadius);
        grad.setColorAt(0.00, QColor(200, 200, 200, static_cast<int>(200 * m_alpha)));
        grad.setColorAt(0.70, QColor(180, 180, 185, static_cast<int>(160 * m_alpha)));
        grad.setColorAt(1.00, QColor(160, 160, 165, static_cast<int>(60  * m_alpha)));

        painter->setPen(QPen(QColor(255, 255, 255, static_cast<int>(120 * m_alpha)), 1.0));
        painter->setBrush(grad);
        painter->drawEllipse(m_origin, m_pixelRadius, m_pixelRadius);
    }

    painter->restore();
}

// ─── OcclusionRenderer ────────────────────────────────────────────────────────

OcclusionRenderer::OcclusionRenderer(QGraphicsScene* scene, QObject* parent)
    : QObject(parent), m_scene(scene)
{}

OcclusionRenderer::~OcclusionRenderer()
{
    // Guard: the scene may already have destroyed its items if it was
    // deleted before us (e.g. during application shutdown).
    for (auto* item : m_flashItems) {
        if (item->scene()) m_scene->removeItem(item);
        delete item;
    }
    for (auto* item : m_smokeItems) {
        if (item->scene()) m_scene->removeItem(item);
        delete item;
    }
}

void OcclusionRenderer::loadMap(const QString& mapName)
{
    if (m_currentMap == mapName) return;
    m_currentMap = mapName;
    m_geometry   = MapGeometry::forMap(mapName);
}

// ─── drawFlashes ──────────────────────────────────────────────────────────────

void OcclusionRenderer::drawFlashes(const QVector<FlashData>& flashes, int currentTick)
{
    MapCoordTransform xform = MapCoordTransform::forMap(m_currentMap);
    double pixelRadius = xform.toPixelRadius(kFlashRadiusWorldUnits);

    for (const auto& flash : flashes) {
        QPointF origin = xform.toScreen(flash.x, flash.y);

        int ticksElapsed = std::max(0, currentTick - flash.startTick);
        double progress  = std::min(1.0, (double)ticksElapsed / 128.0);
        double alpha     = 1.0 - progress;
        if (alpha <= 0.01) continue;

        QVector<QPointF> poly = VisibilityPolygon::calculate(
            origin.x(), origin.y(), m_geometry.segments, pixelRadius);
        if (poly.isEmpty()) continue;

        auto* item = new OcclusionGraphicsItem(OcclusionGraphicsItem::Effect::Flash);
        item->setZValue(kOcclusionZValue);
        m_scene->addItem(item);
        item->setVisibilityPolygon(poly, origin, pixelRadius, alpha);
        m_flashItems.append(item);
    }
}

// ─── drawSmokes ───────────────────────────────────────────────────────────────

void OcclusionRenderer::drawSmokes(const QVector<SmokeData>& smokes)
{
    MapCoordTransform xform = MapCoordTransform::forMap(m_currentMap);
    double pixelRadius = xform.toPixelRadius(kSmokeRadiusWorldUnits);

    for (const auto& smoke : smokes) {
        QPointF origin = xform.toScreen(smoke.x, smoke.y);

        QVector<QPointF> poly = VisibilityPolygon::calculate(
            origin.x(), origin.y(), m_geometry.segments, pixelRadius);
        if (poly.isEmpty()) continue;

        auto* item = new OcclusionGraphicsItem(OcclusionGraphicsItem::Effect::Smoke);
        item->setZValue(kOcclusionZValue);
        m_scene->addItem(item);
        item->setVisibilityPolygon(poly, origin, pixelRadius, 1.0);
        m_smokeItems.append(item);
    }
}

// ─── Main update ──────────────────────────────────────────────────────────────

void OcclusionRenderer::updateOcclusion(const FrameData& frame, const QString& mapName)
{
    loadMap(mapName);

    // Delete-and-recreate every tick: eliminates stale ghost items.
    // Mirrors the exact same pattern MapGraphicsView uses for m_smokeItems etc.
    for (auto* item : m_flashItems) {
        if (item->scene()) m_scene->removeItem(item);
        delete item;
    }
    m_flashItems.clear();

    for (auto* item : m_smokeItems) {
        if (item->scene()) m_scene->removeItem(item);
        delete item;
    }
    m_smokeItems.clear();

    drawFlashes(frame.flashes, frame.tick);
    drawSmokes(frame.smokes);
}

// ─── Part 4: Flash blind validation ──────────────────────────────────────────

bool OcclusionRenderer::validateFlashBlind(
    const QPointF& playerPos,
    double          viewYawDeg,
    const QPointF& flashOrigin,
    const QVector<QPointF>& polygon,
    double flashDuration)
{
    if (!VisibilityPolygon::containsPoint(polygon, playerPos)) return false;

    double viewRad  = viewYawDeg * M_PI / 180.0;
    double viewDirX = std::cos(viewRad);
    double viewDirY = std::sin(viewRad);

    double toFlashX = flashOrigin.x() - playerPos.x();
    double toFlashY = flashOrigin.y() - playerPos.y();
    double dot = viewDirX * toFlashX + viewDirY * toFlashY;

    if (dot <= 0.0) return false;
    if (flashDuration <= 0.0) return false;

    return true;
}
