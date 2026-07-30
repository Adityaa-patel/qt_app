/*
 * VisibilityPolygon.h
 * -------------------
 * Pure-math 2D Visibility Polygon algorithm.
 *
 * Decoupled from Qt rendering so the same functions can be unit-tested or
 * called from any thread without touching a QPainter.
 *
 * Algorithm outline:
 *   1. Represent map walls as a flat array of Segment2D (line pairs).
 *   2. Collect all unique segment end-point angles relative to the light origin.
 *   3. For each angle cast 3 rays (base, base−ε, base+ε) to handle corners.
 *   4. Per ray: find the closest intersecting wall segment using the T1/T2
 *      parametric formula described in the specification.
 *   5. Sort hit-points by angle → closed polygon boundary.
 */

#ifndef VISIBILITY_POLYGON_H
#define VISIBILITY_POLYGON_H

#include <QPointF>
#include <QVector>
#include <QString>
#include <optional>
#include <cmath>

// ── Data types ────────────────────────────────────────────────────────────────

/** A single wall segment in radar/screen-pixel space. */
struct Segment2D {
    QPointF a;   ///< start point (screen pixels)
    QPointF b;   ///< end   point (screen pixels)
};

/** Result of a single ray cast – the closest hit point and its angle. */
struct RayHit {
    QPointF point;   ///< screen-pixel hit position
    double  angle;   ///< atan2 angle relative to origin (radians)
    double  t1;      ///< parametric distance along the ray
};

// ── Coordinate conversion ─────────────────────────────────────────────────────

/**
 * MapCoordTransform
 *
 * Encapsulates the per-map pos_x / pos_y / scale values taken directly
 * from MapGraphicsView::mapToRadar() so that any subsystem can convert
 * CS2 world coordinates to radar/screen-pixel space without hard-coding
 * or repeating the numbers.
 *
 * Formula (matches the existing application convention):
 *   screen_x = (world_x − pos_x) / scale
 *   screen_y = (pos_y  − world_y) / scale
 */
struct MapCoordTransform {
    double posX  = -3000.0;
    double posY  =  3000.0;
    double scale =     5.0;

    /** Convert a CS2 world-space point to radar pixel coordinates. */
    [[nodiscard]] QPointF toScreen(double worldX, double worldY) const noexcept {
        return {
            (worldX - posX) / scale,
            (posY   - worldY) / scale
        };
    }

    /** Convert a radar pixel coordinate back to CS2 world space. */
    [[nodiscard]] QPointF toWorld(double screenX, double screenY) const noexcept {
        return {
            screenX * scale + posX,
            posY - screenY * scale
        };
    }

    /**
     * Convert a world-space radius (CS2 units) into a pixel-space radius.
     * Because scale is uniform this is simply: units / scale.
     */
    [[nodiscard]] double toPixelRadius(double worldUnits) const noexcept {
        return worldUnits / scale;
    }

    /** Build the transform from a map name – mirrors MapGraphicsView::mapToRadar(). */
    static MapCoordTransform forMap(const QString& mapName);
};

// ── Map geometry ──────────────────────────────────────────────────────────────

/**
 * MapGeometry
 *
 * Holds the set of wall segments for a single map layer (upper / lower).
 * Segments are stored in radar/screen pixel space so they can be compared
 * directly with converted grenade positions without extra transforms.
 *
 * The loader inflates each map's known bounding box plus interior walls as
 * chains of Segment2D. Curved or angled walls are approximated as connected
 * line segments.
 */
struct MapGeometry {
    QVector<Segment2D> segments;

    /** Convenience: append a chain of connected points as individual segments. */
    void addChain(std::initializer_list<QPointF> points);

    /** Convenience: append a closed polygon (last point reconnects to first). */
    void addPolygon(std::initializer_list<QPointF> points);

    /** Build geometry for a given map name (radar-pixel space). */
    static MapGeometry forMap(const QString& mapName);
};

// ── Core algorithm ────────────────────────────────────────────────────────────

/**
 * VisibilityPolygon
 *
 * Stateless helper class (all static functions) implementing the 2D
 * visibility / shadow algorithm described in the specification.
 */
class VisibilityPolygon {
public:
    VisibilityPolygon() = delete;

    /**
     * Calculate the 2D visibility polygon centred at (originX, originY).
     *
     * @param originX     Light/grenade position in radar pixel space (X).
     * @param originY     Light/grenade position in radar pixel space (Y).
     * @param segments    Wall segments in radar pixel space.
     * @param maxRadius   Maximum view range in pixels.  Rays beyond this
     *                    distance are clipped (pass 1e9 for unlimited).
     * @return            Sorted polygon vertices in clockwise order around
     *                    the origin.  Connect them into a QPolygonF to draw.
     */
    static QVector<QPointF> calculate(
        double originX,
        double originY,
        const QVector<Segment2D>& segments,
        double maxRadius = 1e9
    );

    /**
     * Test whether a screen-space point lies inside a visibility polygon.
     *
     * Uses the winding-number / ray-casting point-in-polygon test.
     * Returns true when the point is fully visible from the light origin.
     */
    static bool containsPoint(const QVector<QPointF>& polygon, const QPointF& pt);

private:
    /**
     * Cast a single ray from (ox, oy) in direction (dx, dy) against all
     * wall segments.  Returns the closest valid intersection, or nullopt if
     * the ray hits nothing within maxRadius.
     */
    static std::optional<RayHit> castRay(
        double ox, double oy,
        double dx, double dy,
        const QVector<Segment2D>& segments,
        double maxRadius
    );

    /**
     * Clip the visibility polygon to a circle of radius maxRadius.
     * Only called when maxRadius is finite (< 1e8).
     */
    static QVector<QPointF> clipToCircle(
        const QVector<QPointF>& poly,
        double ox, double oy,
        double radius
    );
};

#endif // VISIBILITY_POLYGON_H
