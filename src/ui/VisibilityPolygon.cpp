/*
 * VisibilityPolygon.cpp
 * ─────────────────────
 * Implementation of the 2D Visibility Polygon algorithm and map geometry loader.
 *
 * Key math references (all notation matches the specification):
 *
 *   Ray:     P = Rp + t * Rd    (origin Rp, direction Rd)
 *   Segment: P = Sp + t * Sd    (start Sp, direction Sd)
 *
 *   T2 = (Rdx*(Spy - Rpy) + Rdy*(Rpx - Spx)) / (Sdx*Rdy - Sdy*Rdx)
 *   T1 = (Spx + Sdx*T2 - Rpx) / Rdx
 *        (fall back to Y component when Rdx ≈ 0)
 *
 *   Intersection valid iff T1 > 0  AND  0 ≤ T2 ≤ 1.
 *   We keep the hit with the smallest T1 for each ray.
 */

#include "VisibilityPolygon.h"

#include <algorithm>
#include <cmath>
#include <limits>

// ─── small constants ───────────────────────────────────────────────────────────

static constexpr double kEps      = 1e-9;   ///< near-zero tolerance
static constexpr double kAngleNudge = 1e-5; ///< corner-bypass nudge (spec §2.1)

// ─── MapCoordTransform ────────────────────────────────────────────────────────

MapCoordTransform MapCoordTransform::forMap(const QString& mapName)
{
    QString n = mapName.toLower();
    MapCoordTransform t;

    if (n.contains("mirage")) {
        t.posX = -3230; t.posY =  1713; t.scale = 5.00;
    } else if (n.contains("inferno")) {
        t.posX = -2087; t.posY =  3870; t.scale = 4.90;
    } else if (n.contains("dust2")) {
        t.posX = -2476; t.posY =  3239; t.scale = 4.40;
    } else if (n.contains("nuke")) {
        t.posX = -3453; t.posY =  2887; t.scale = 7.00;
    } else if (n.contains("overpass")) {
        t.posX = -4831; t.posY =  1781; t.scale = 5.20;
    } else if (n.contains("ancient")) {
        t.posX = -2940; t.posY =  2160; t.scale = 4.98;
    } else if (n.contains("anubis")) {
        t.posX = -2815; t.posY =  3330; t.scale = 5.23;
    } else if (n.contains("vertigo")) {
        t.posX = -3168; t.posY =  1762; t.scale = 4.00;
    }
    return t;
}

// ─── MapGeometry helpers ──────────────────────────────────────────────────────

void MapGeometry::addChain(std::initializer_list<QPointF> points)
{
    auto it  = points.begin();
    auto end = points.end();
    if (it == end) return;

    QPointF prev = *it++;
    while (it != end) {
        segments.append({ prev, *it });
        prev = *it++;
    }
}

void MapGeometry::addPolygon(std::initializer_list<QPointF> points)
{
    addChain(points);
    // close the polygon
    auto it  = points.begin();
    auto end = points.end();
    if (it == end) return;
    QPointF first = *it;
    QPointF last  = first;
    while (it != end) last = *it++;
    segments.append({ last, first });
}

// ─── Per-map wall segment loader ───────────────────────────────────────────────
//
// NOTE: These segments are stored in *radar pixel* space (1024×1024 image).
//       The conversion from raw CS2 world coordinates uses MapCoordTransform::forMap().
//       Complex curved geometry is approximated as chains of short line segments.
//
// The outer bounding box (map border) is always added as a hard wall so that
// rays can never escape the image canvas.  Interior rooms are approximated
// from the radar image silhouette.  Add more detail as needed.
//
// Legend for the pixel coordinates below:
//   All values were derived by tracing the 1024×1024 radar PNG files
//   at the paths: map/<mapname>_radar_psd.png

static void addBoundingBox(MapGeometry& g, double margin = 0.0)
{
    double lo = margin;
    double hi = 1024.0 - margin;
    g.addPolygon({
        {lo, lo}, {hi, lo}, {hi, hi}, {lo, hi}
    });
}

// ── de_mirage ─────────────────────────────────────────────────────────────────
static MapGeometry buildMirage()
{
    MapGeometry g;
    addBoundingBox(g);

    // ── CT Spawn / Palace corridor (right side) ───
    g.addChain({ {680,150}, {820,150}, {820,310}, {680,310}, {680,150} });

    // ── Mid connector boxes ───
    g.addChain({ {450,430}, {560,430}, {560,490}, {450,490}, {450,430} });

    // ── A site inner wall ───
    g.addChain({ {200,160}, {370,160}, {370,230}, {270,280}, {200,280}, {200,160} });

    // ── B apartments block ───
    g.addChain({ {760,570}, {920,570}, {920,740}, {760,740}, {760,570} });

    // ── Underground tunnel (approx) ───
    g.addChain({ {380,620}, {480,620}, {480,680}, {380,680}, {380,620} });

    return g;
}

// ── de_dust2 ──────────────────────────────────────────────────────────────────
static MapGeometry buildDust2()
{
    MapGeometry g;
    addBoundingBox(g);

    // ── T Spawn building ───
    g.addChain({ {120,780}, {300,780}, {300,900}, {120,900}, {120,780} });

    // ── Mid doors / window walls ───
    g.addChain({ {400,440}, {500,440}, {500,510}, {400,510}, {400,440} });

    // ── Long A connector wall ───
    g.addChain({ {130,200}, {600,200}, {600,280} });

    // ── A site box cluster ───
    g.addChain({ {700,230}, {780,230}, {780,330}, {700,330}, {700,230} });
    g.addChain({ {650,250}, {700,250}, {700,310}, {650,310}, {650,250} });

    // ── B site backstop ───
    g.addChain({ {170,470}, {280,470}, {280,570}, {170,570}, {170,470} });

    // ── Short A stairs/catwalk ───
    g.addChain({ {570,430}, {640,430}, {640,540}, {570,540} });

    return g;
}

// ── de_inferno ────────────────────────────────────────────────────────────────
static MapGeometry buildInferno()
{
    MapGeometry g;
    addBoundingBox(g);

    // ── Banana (long) left wall ───
    g.addChain({ {110,700}, {110,430}, {230,380} });

    // ── A site inner boxes ───
    g.addChain({ {680,180}, {780,180}, {780,280}, {680,280}, {680,180} });

    // ── CT arch / corridor ───
    g.addChain({ {700,380}, {800,380}, {800,480}, {700,480}, {700,380} });

    // ── B apartments long wall ───
    g.addChain({ {200,200}, {200,550}, {350,550} });

    // ── Library inner corner ───
    g.addChain({ {460,380}, {560,380}, {560,480}, {460,480}, {460,380} });

    return g;
}

// ── de_nuke ───────────────────────────────────────────────────────────────────
static MapGeometry buildNuke()
{
    MapGeometry g;
    addBoundingBox(g);

    // ── Main building outer shell ───
    g.addChain({ {230,220}, {770,220}, {770,750}, {230,750}, {230,220} });

    // ── Silo exterior ───
    // Silo is roughly circular; approximate with an octagon
    {
        double cx = 512, cy = 460, r = 110;
        int N = 8;
        QVector<QPointF> pts;
        for (int i = 0; i < N; ++i) {
            double a = 2.0 * M_PI * i / N;
            pts.append({ cx + r*std::cos(a), cy + r*std::sin(a) });
        }
        for (int i = 0; i < N; ++i) {
            g.segments.append({ pts[i], pts[(i+1)%N] });
        }
    }

    // ── Interior dividing wall (ramp room / CT) ───
    g.addChain({ {390,430}, {630,430} });

    return g;
}

// ── de_overpass ───────────────────────────────────────────────────────────────
static MapGeometry buildOverpass()
{
    MapGeometry g;
    addBoundingBox(g);

    // ── Canal water channel ───
    g.addChain({ {350,500}, {650,500}, {650,600}, {350,600}, {350,500} });

    // ── A site ramp block ───
    g.addChain({ {200,180}, {340,180}, {340,330}, {200,330}, {200,180} });

    // ── Short connector wall ───
    g.addChain({ {510,360}, {640,360}, {640,490} });

    // ── B site bunker ───
    g.addChain({ {700,600}, {850,600}, {850,800}, {700,800}, {700,600} });

    return g;
}

// ── de_ancient ────────────────────────────────────────────────────────────────
static MapGeometry buildAncient()
{
    MapGeometry g;
    addBoundingBox(g);

    // ── A site outer wall ───
    g.addChain({ {600,160}, {820,160}, {820,380} });

    // ── Mid connector ───
    g.addChain({ {430,400}, {570,400}, {570,520}, {430,520}, {430,400} });

    // ── B ruins wall ───
    g.addChain({ {160,500}, {310,500}, {310,650}, {160,650}, {160,500} });

    return g;
}

// ── de_anubis ─────────────────────────────────────────────────────────────────
static MapGeometry buildAnubis()
{
    MapGeometry g;
    addBoundingBox(g);

    // ── A site pyramid block ───
    g.addChain({ {630,200}, {780,200}, {780,370}, {630,370}, {630,200} });

    // ── Connector pillars ───
    g.addChain({ {430,430}, {510,430}, {510,510}, {430,510}, {430,430} });

    // ── B site ruins ───
    g.addChain({ {200,580}, {380,580}, {380,750}, {200,750}, {200,580} });

    // ── Canal bank wall ───
    g.addChain({ {250,300}, {430,300}, {430,430} });

    return g;
}

MapGeometry MapGeometry::forMap(const QString& mapName)
{
    QString n = mapName.toLower();

    if (n.contains("mirage"))   return buildMirage();
    if (n.contains("dust2"))    return buildDust2();
    if (n.contains("inferno"))  return buildInferno();
    if (n.contains("nuke"))     return buildNuke();
    if (n.contains("overpass")) return buildOverpass();
    if (n.contains("ancient"))  return buildAncient();
    if (n.contains("anubis"))   return buildAnubis();

    // Generic fallback: just a bounding box
    MapGeometry g;
    addBoundingBox(g);
    return g;
}

// ─── Ray-segment intersection ─────────────────────────────────────────────────

std::optional<RayHit> VisibilityPolygon::castRay(
    double ox, double oy,
    double dx, double dy,
    const QVector<Segment2D>& segments,
    double maxRadius)
{
    double bestT1 = std::numeric_limits<double>::max();
    QPointF bestPt;

    for (const auto& seg : segments) {
        // Segment direction
        double sdx = seg.b.x() - seg.a.x();
        double sdy = seg.b.y() - seg.a.y();

        // Denominator of the T2 formula: Sdx*Rdy - Sdy*Rdx
        double denom = sdx * dy - sdy * dx;

        // Parallel lines – no intersection
        if (std::abs(denom) < kEps) continue;

        // T2 (parametric along the *segment*)
        // T2 = (Rdx*(Spy - Rpy) + Rdy*(Rpx - Spx)) / (Sdx*Rdy - Sdy*Rdx)
        double t2 = (dx * (seg.a.y() - oy) + dy * (ox - seg.a.x())) / denom;

        // Must hit the segment (0 ≤ T2 ≤ 1)
        if (t2 < -kEps || t2 > 1.0 + kEps) continue;

        // T1 (parametric along the *ray*)
        // T1 = (Spx + Sdx*T2 - Rpx) / Rdx   (use Y version when Rdx ≈ 0)
        double t1;
        if (std::abs(dx) > kEps) {
            t1 = (seg.a.x() + sdx * t2 - ox) / dx;
        } else {
            if (std::abs(dy) < kEps) continue;
            t1 = (seg.a.y() + sdy * t2 - oy) / dy;
        }

        // Ray must go forward (T1 > 0) and not exceed the radius budget
        if (t1 < kEps)      continue;
        if (t1 > maxRadius) continue;

        if (t1 < bestT1) {
            bestT1 = t1;
            bestPt = { ox + dx * t1, oy + dy * t1 };
        }
    }

    if (bestT1 == std::numeric_limits<double>::max()) return std::nullopt;

    return RayHit{ bestPt, std::atan2(bestPt.y() - oy, bestPt.x() - ox), bestT1 };
}

// ─── Main algorithm ───────────────────────────────────────────────────────────

QVector<QPointF> VisibilityPolygon::calculate(
    double originX,
    double originY,
    const QVector<Segment2D>& segments,
    double maxRadius)
{
    // ── Step 1: collect unique angles from all segment vertices ───────────────
    QVector<double> angles;
    angles.reserve(segments.size() * 2 * 3); // 2 vertices × 3 rays each

    for (const auto& seg : segments) {
        for (const QPointF& v : { seg.a, seg.b }) {
            double base = std::atan2(v.y() - originY, v.x() - originX);
            // Step 2: corner-bypass triple-ray trick
            angles.append(base - kAngleNudge);
            angles.append(base);
            angles.append(base + kAngleNudge);
        }
    }

    // ── Step 3: cast each ray, keep closest hit ───────────────────────────────
    struct AngledPoint { QPointF pt; double angle; };
    QVector<AngledPoint> hits;
    hits.reserve(angles.size());

    for (double angle : angles) {
        double dx = std::cos(angle);
        double dy = std::sin(angle);

        auto hit = castRay(originX, originY, dx, dy, segments, maxRadius);

        if (hit) {
            hits.append({ hit->point, angle });
        } else if (maxRadius < 1e8) {
            // No wall hit → extend to the max radius circle
            hits.append({
                { originX + dx * maxRadius, originY + dy * maxRadius },
                angle
            });
        }
    }

    // ── Step 4: sort by angle (clockwise / ascending atan2) ──────────────────
    std::sort(hits.begin(), hits.end(), [](const AngledPoint& a, const AngledPoint& b) {
        return a.angle < b.angle;
    });

    // ── Step 5: extract vertex positions ─────────────────────────────────────
    QVector<QPointF> poly;
    poly.reserve(hits.size());
    for (const auto& h : hits) {
        poly.append(h.pt);
    }

    // ── Optionally clip to a circle ───────────────────────────────────────────
    if (maxRadius < 1e8) {
        poly = clipToCircle(poly, originX, originY, maxRadius);
    }

    return poly;
}

// ─── Point-in-polygon (winding number test) ──────────────────────────────────

bool VisibilityPolygon::containsPoint(const QVector<QPointF>& polygon, const QPointF& pt)
{
    int n = polygon.size();
    if (n < 3) return false;

    int winding = 0;
    for (int i = 0; i < n; ++i) {
        const QPointF& a = polygon[i];
        const QPointF& b = polygon[(i + 1) % n];

        if (a.y() <= pt.y()) {
            if (b.y() > pt.y()) {
                // Upward crossing
                double cross = (b.x() - a.x()) * (pt.y() - a.y())
                             - (pt.x() - a.x()) * (b.y() - a.y());
                if (cross > 0) ++winding;
            }
        } else {
            if (b.y() <= pt.y()) {
                // Downward crossing
                double cross = (b.x() - a.x()) * (pt.y() - a.y())
                             - (pt.x() - a.x()) * (b.y() - a.y());
                if (cross < 0) --winding;
            }
        }
    }
    return winding != 0;
}

// ─── Circle clip ─────────────────────────────────────────────────────────────
// Sutherland–Hodgman style clip against a circle approximated as a 64-gon.

QVector<QPointF> VisibilityPolygon::clipToCircle(
    const QVector<QPointF>& poly,
    double ox, double oy,
    double radius)
{
    // Simple per-vertex clamping: if a vertex is beyond the radius, project
    // it onto the circle surface.  This is a fast approximation that works
    // well for the flashbang/smoke use-case where the polygon vertices are
    // already mostly driven by wall geometry.
    QVector<QPointF> result;
    result.reserve(poly.size());

    for (const QPointF& p : poly) {
        double dx = p.x() - ox;
        double dy = p.y() - oy;
        double dist = std::sqrt(dx * dx + dy * dy);

        if (dist > radius && dist > kEps) {
            double scale = radius / dist;
            result.append({ ox + dx * scale, oy + dy * scale });
        } else {
            result.append(p);
        }
    }
    return result;
}
