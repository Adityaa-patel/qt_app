#include "MapGraphicsView.h"
#include "AppPaths.h"
#include "HeatmapGraphicsItem.h"
#include "PlayerGraphicsItem.h"
#include <QCoreApplication>
#include <QDir>
#include <QScrollBar>
#include <cmath>

MapGraphicsView::MapGraphicsView(QWidget *parent)
    : QGraphicsView(parent), currentIsUpperView(true) {
  scene = new QGraphicsScene(this);
  setScene(scene);
  m_occlusionRenderer = new OcclusionRenderer(scene, this);

  setRenderHint(QPainter::Antialiasing);
  setRenderHint(QPainter::SmoothPixmapTransform);
  setTransformationAnchor(QGraphicsView::AnchorUnderMouse);

  lowerMapItem = new QGraphicsPixmapItem();
  upperMapItem = new QGraphicsPixmapItem();
  heatmapItem = new HeatmapGraphicsItem();
  heatmapItem->setZValue(10); // Heatmap overlays on top of map images

  scene->addItem(lowerMapItem);
  scene->addItem(upperMapItem);
  scene->addItem(heatmapItem);

  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setAlignment(Qt::AlignLeft | Qt::AlignTop); // Crucial for manual zoom math
  setFrameShape(QFrame::NoFrame);
}

void MapGraphicsView::updateMap(const QString &mapName, bool isUpperView,
                                double offsetX, double offsetY, double zoom) {
  currentIsUpperView = isUpperView;

  if (currentMapName != mapName) {
    currentMapName = mapName;

    qDeleteAll(m_playerItems);
    m_playerItems.clear();

    QString basePath = AppPaths::mapDir() + "/";
    QString upperPath = basePath + mapName + "_radar_psd.png";

    upperMapItem->setPixmap(QPixmap(upperPath));
    m_mapMask =
        QImage(upperPath); // Load image for raycasting collision detection

    if (mapName == "de_nuke") {
      lowerMapItem->setPixmap(
          QPixmap(basePath + mapName + "_lower_radar_psd.png"));
      lowerMapItem->setVisible(true);
    } else {
      lowerMapItem->setVisible(false);
    }
  }

  if (isUpperView) {
    lowerMapItem->setZValue(0);
    lowerMapItem->setOpacity(0.4); // Dimmed

    upperMapItem->setZValue(1);
    upperMapItem->setOpacity(1.0); // Fullbright
  } else {
    upperMapItem->setZValue(0);
    upperMapItem->setOpacity(0.4); // Dimmed

    lowerMapItem->setZValue(1);
    lowerMapItem->setOpacity(1.0); // Fullbright
  }

  if (!m_initialTransformApplied) {
    resetTransform();
    scale(zoom, zoom);
    m_zoomFactor = zoom;
    m_initialTransformApplied = true;
  }
}

QPointF MapGraphicsView::mapToRadar(const QString &mapName, double worldX,
                                    double worldY) {
  double pos_x = -3000;
  double pos_y = 3000;
  double scale = 5.0;

  QString norm = mapName.toLower();
  if (norm.contains("mirage")) {
    pos_x = -3230;
    pos_y = 1713;
    scale = 5.0;
  } else if (norm.contains("inferno")) {
    pos_x = -2087;
    pos_y = 3870;
    scale = 4.9;
  } else if (norm.contains("dust2")) {
    pos_x = -2476;
    pos_y = 3239;
    scale = 4.4;
  } else if (norm.contains("nuke")) {
    pos_x = -3453;
    pos_y = 2887;
    scale = 7.0;
  } else if (norm.contains("overpass")) {
    pos_x = -4831;
    pos_y = 1781;
    scale = 5.2;
  } else if (norm.contains("ancient")) {
    pos_x = -2940;
    pos_y = 2160;
    scale = 4.98;
  } else if (norm.contains("anubis")) {
    pos_x = -2815;
    pos_y = 3330;
    scale = 5.23;
  } else if (norm.contains("vertigo")) {
    pos_x = -3168;
    pos_y = 1762;
    scale = 4.0;
  }

  double u = (worldX - pos_x) / scale;
  double v = (pos_y - worldY) / scale;
  return QPointF(u, v);
}

double MapGraphicsView::getAimLineLength(const QPointF &startPos,
                                         double angleRad) {
  if (m_mapMask.isNull())
    return 3000.0; // Fallback

  double dx = cos(angleRad);
  double dy = -sin(angleRad); // Qt Y is inverted

  double length = 0.0;
  double x = startPos.x();
  double y = startPos.y();

  while (length < 3000.0) {
    int px = static_cast<int>(x);
    int py = static_cast<int>(y);

    if (px < 0 || px >= m_mapMask.width() || py < 0 ||
        py >= m_mapMask.height()) {
      break;
    }

    if (qAlpha(m_mapMask.pixel(px, py)) < 10) {
      break;
    }

    x += dx * 5.0; // Step by 5 pixels for performance
    y += dy * 5.0;
    length += 5.0;
  }

  return length;
}

void MapGraphicsView::updatePlayers(const FrameData &frame,
                                    int animationDurationMs) {
  for (auto *item : m_playerItems) {
    item->setVisible(false);
  }

  auto plotTeam = [&](const QVector<PlayerFrameData> &players,
                      const QColor &color) {
    int playerIndex = 1;
    for (const auto &p : players) {
      PlayerGraphicsItem *item = m_playerItems.value(p.steamID, nullptr);
      if (!item) {
        item = new PlayerGraphicsItem(p.steamID, p.name, playerIndex);
        scene->addItem(item);
        item->setZValue(20); // Render players above heatmaps
        m_playerItems.insert(p.steamID, item);

        connect(item, &PlayerGraphicsItem::clicked, this,
                [this](qint64 steamID) { emit playerClicked(steamID); });
      }

      item->setAnimationDuration(animationDurationMs);
      item->setPlayerColor(color);
      QPointF radarPos = mapToRadar(currentMapName, p.x, p.y);
      double aimLineLength = getAimLineLength(radarPos, p.viewX * M_PI / 180.0);
      item->updateState(p, radarPos, aimLineLength, false, false, false);
      item->setVisible(true);
      playerIndex++;
    }
  };

  plotTeam(frame.t.players, QColor(229, 107, 63));  // Orange for T
  plotTeam(frame.ct.players, QColor(74, 144, 226)); // Blue for CT
}

void MapGraphicsView::showHeatmap(const QVector<PlayerFrameData> &points,
                                  double smoothing) {
  QRectF bounds(0, 0, 1024, 1024);
  heatmapItem->updateData(points, smoothing, currentIsUpperView, bounds,
                          currentMapName, m_mapMask);
  heatmapItem->setVisible(true);
}

void MapGraphicsView::clearHeatmap() { heatmapItem->setVisible(false); }

void MapGraphicsView::clearPlayers() {
  qDeleteAll(m_playerItems);
  m_playerItems.clear();
}

void MapGraphicsView::updateGrenades(const FrameData &frame) {
  for (auto *item : m_smokeItems) {
    scene->removeItem(item);
    delete item;
  }
  m_smokeItems.clear();

  for (auto *item : m_fireItems) {
    scene->removeItem(item);
    delete item;
  }
  m_fireItems.clear();

  for (auto *item : m_trajectoryItems) {
    scene->removeItem(item);
    delete item;
  }
  m_trajectoryItems.clear();

  for (auto *item : m_nadeItems) {
    scene->removeItem(item);
    delete item;
  }
  m_nadeItems.clear();

  for (auto *item : m_flashItems) {
    scene->removeItem(item);
    delete item;
  }
  m_flashItems.clear();

  const double smokeRadiusUnits = 144.0;
  const double fireRadiusUnits  = 80.0;
  const double nadeRadiusUnits  = 150.0;
  const double flashRadiusUnits = 150.0;

  // ── Smoke clouds ──────────────────────────────────────────────────────────
  if (m_overlaySettings.showSmokes) {
    for (const auto &smoke : frame.smokes) {
      QPointF center = mapToRadar(currentMapName, smoke.x, smoke.y);
      QPointF edge   = mapToRadar(currentMapName, smoke.x + smokeRadiusUnits, smoke.y);
      double pixelRadius = std::abs(edge.x() - center.x());
      if (pixelRadius < 5.0) pixelRadius = 28.0;

      auto *ellipse = new QGraphicsEllipseItem(center.x() - pixelRadius,
                                               center.y() - pixelRadius,
                                               pixelRadius * 2, pixelRadius * 2);
      ellipse->setPen(QPen(QColor(255, 255, 255, 180), 1.5));
      ellipse->setBrush(QColor(255, 255, 255, 50));
      ellipse->setZValue(15);
      scene->addItem(ellipse);
      m_smokeItems.append(ellipse);

      if (m_overlaySettings.showTrajectories && !smoke.trajectory.empty()) {
        QPainterPath path;
        QPointF startPt = mapToRadar(currentMapName, smoke.trajectory[0].first, smoke.trajectory[0].second);
        path.moveTo(startPt);
        for (size_t i = 1; i < smoke.trajectory.size(); ++i)
            path.lineTo(mapToRadar(currentMapName, smoke.trajectory[i].first, smoke.trajectory[i].second));
        auto *pathItem = new QGraphicsPathItem(path);
        QPen trajPen(QColor(255, 255, 255, 200));
        trajPen.setCosmetic(true); trajPen.setWidth(2);
        pathItem->setPen(trajPen); pathItem->setZValue(16);
        scene->addItem(pathItem); m_trajectoryItems.append(pathItem);
      }
    }
  }

  // ── Fire zones ────────────────────────────────────────────────────────────
  if (m_overlaySettings.showFires) {
    for (const auto &fire : frame.fires) {
      QPointF center = mapToRadar(currentMapName, fire.x, fire.y);
      QPointF edge   = mapToRadar(currentMapName, fire.x + fireRadiusUnits, fire.y);
      double pixelRadius = std::abs(edge.x() - center.x());
      if (pixelRadius < 3.0) pixelRadius = 16.0;

      auto *ellipse = new QGraphicsEllipseItem(center.x() - pixelRadius,
                                               center.y() - pixelRadius,
                                               pixelRadius * 2, pixelRadius * 2);
      ellipse->setPen(QPen(QColor(255, 60, 30, 200), 1.5));
      ellipse->setBrush(QColor(255, 50, 20, 60));
      ellipse->setZValue(15);
      scene->addItem(ellipse); m_fireItems.append(ellipse);

      if (m_overlaySettings.showTrajectories && !fire.trajectory.empty()) {
        QPainterPath path;
        QPointF startPt = mapToRadar(currentMapName, fire.trajectory[0].first, fire.trajectory[0].second);
        path.moveTo(startPt);
        for (size_t i = 1; i < fire.trajectory.size(); ++i)
            path.lineTo(mapToRadar(currentMapName, fire.trajectory[i].first, fire.trajectory[i].second));
        auto *pathItem = new QGraphicsPathItem(path);
        QPen trajPen(QColor(255, 120, 60, 200));
        trajPen.setCosmetic(true); trajPen.setWidth(2);
        pathItem->setPen(trajPen); pathItem->setZValue(16);
        scene->addItem(pathItem); m_trajectoryItems.append(pathItem);
      }
    }
  }

  // ── HE Grenades ───────────────────────────────────────────────────────────
  if (m_overlaySettings.showNades) {
    for (const auto &nade : frame.nades) {
      QPointF center = mapToRadar(currentMapName, nade.x, nade.y);
      QPointF edge   = mapToRadar(currentMapName, nade.x + nadeRadiusUnits, nade.y);
      double pixelRadius = std::abs(edge.x() - center.x());
      if (pixelRadius < 3.0) pixelRadius = 16.0;

      int ticksElapsed = std::max(0, frame.tick - nade.startTick);
      double progress  = std::min(1.0, (double)ticksElapsed / 128.0);
      int fillAlpha = static_cast<int>(150 * (1.0 - progress));
      int penAlpha  = static_cast<int>(200 * (1.0 - progress));
      if ((ticksElapsed / 8) % 2 == 0) {
          fillAlpha = std::min(255, fillAlpha + 50);
          penAlpha  = std::min(255, penAlpha  + 50);
      }
      auto *ellipse = new QGraphicsEllipseItem(
          center.x() - pixelRadius, center.y() - pixelRadius,
          pixelRadius * 2, pixelRadius * 2);
      ellipse->setPen(QPen(QColor(255, 255, 0, penAlpha), 1.5));
      ellipse->setBrush(QColor(255, 255, 0, fillAlpha));
      ellipse->setZValue(15);
      scene->addItem(ellipse); m_nadeItems.append(ellipse);

      if (m_overlaySettings.showTrajectories && !nade.trajectory.empty()) {
        QPainterPath path;
        QPointF startPt = mapToRadar(currentMapName, nade.trajectory[0].first, nade.trajectory[0].second);
        path.moveTo(startPt);
        for (size_t i = 1; i < nade.trajectory.size(); ++i)
            path.lineTo(mapToRadar(currentMapName, nade.trajectory[i].first, nade.trajectory[i].second));
        auto *pathItem = new QGraphicsPathItem(path);
        QPen trajPen(QColor(255, 255, 0, penAlpha));
        trajPen.setCosmetic(true); trajPen.setWidth(2);
        pathItem->setPen(trajPen); pathItem->setZValue(16);
        scene->addItem(pathItem); m_trajectoryItems.append(pathItem);
      }
    }
  }

  // ── Flashbang circles ─────────────────────────────────────────────────────
  if (m_overlaySettings.showFlashes) {
    for (const auto &flash : frame.flashes) {
      QPointF center = mapToRadar(currentMapName, flash.x, flash.y);
      QPointF edge   = mapToRadar(currentMapName, flash.x + flashRadiusUnits, flash.y);
      double pixelRadius = std::abs(edge.x() - center.x());
      if (pixelRadius < 5.0) pixelRadius = 28.0;

      int ticksElapsed = std::max(0, frame.tick - flash.startTick);
      double progress  = std::min(1.0, (double)ticksElapsed / 128.0);
      int fillAlpha = static_cast<int>(50  * (1.0 - progress));
      int penAlpha  = static_cast<int>(180 * (1.0 - progress));
      if ((ticksElapsed / 8) % 2 == 0) {
          fillAlpha = std::min(255, fillAlpha + 50);
          penAlpha  = std::min(255, penAlpha  + 50);
      }
      auto *ellipse = new QGraphicsEllipseItem(
          center.x() - pixelRadius, center.y() - pixelRadius,
          pixelRadius * 2, pixelRadius * 2);
      ellipse->setPen(QPen(QColor(200, 220, 255, penAlpha), 1.5));
      ellipse->setBrush(QColor(200, 220, 255, fillAlpha));
      ellipse->setZValue(15);
      scene->addItem(ellipse); m_flashItems.append(ellipse);

      if (m_overlaySettings.showTrajectories && !flash.trajectory.empty()) {
        QPainterPath path;
        QPointF startPt = mapToRadar(currentMapName, flash.trajectory[0].first, flash.trajectory[0].second);
        path.moveTo(startPt);
        for (size_t i = 1; i < flash.trajectory.size(); ++i)
            path.lineTo(mapToRadar(currentMapName, flash.trajectory[i].first, flash.trajectory[i].second));
        auto *pathItem = new QGraphicsPathItem(path);
        QPen trajPen(QColor(200, 220, 255, penAlpha));
        trajPen.setCosmetic(true); trajPen.setWidth(2);
        pathItem->setPen(trajPen); pathItem->setZValue(16);
        scene->addItem(pathItem); m_trajectoryItems.append(pathItem);
      }
    }
  }

  // ── Visibility-polygon occlusion layer ────────────────────────────────────
  if (m_occlusionRenderer) {
    FrameData occlusionFrame = frame;
    if (!m_overlaySettings.showFlashOcclusion) occlusionFrame.flashes.clear();
    if (!m_overlaySettings.showSmokeOcclusion) occlusionFrame.smokes.clear();
    m_occlusionRenderer->updateOcclusion(occlusionFrame, currentMapName);
  }
}

void MapGraphicsView::setOverlaySettings(const OverlaySettings &settings) {
    m_overlaySettings = settings;
}

void MapGraphicsView::wheelEvent(QWheelEvent *event) {
  const double zoomInFactor = 1.15;
  const double zoomOutFactor = 1.0 / zoomInFactor;
  double factor;

  if (event->angleDelta().y() > 0) {
    factor = zoomInFactor;
  } else {
    factor = zoomOutFactor;
  }

  double newZoom = m_zoomFactor * factor;
  if (newZoom < 0.1 || newZoom > 10.0)
    return;
  m_zoomFactor = newZoom;

  scale(factor, factor);
}

void MapGraphicsView::mousePressEvent(QMouseEvent *event) {
  if ((event->button() == Qt::LeftButton &&
       (event->modifiers() & Qt::ControlModifier)) ||
      event->button() == Qt::MiddleButton) {
    m_isDragging = true;
    m_lastMousePos = event->pos();
    setCursor(Qt::ClosedHandCursor);
    event->accept();
  } else {
    QGraphicsView::mousePressEvent(event);
  }
}

void MapGraphicsView::mouseMoveEvent(QMouseEvent *event) {
  if (m_isDragging) {
    QPoint delta = event->pos() - m_lastMousePos;
    m_lastMousePos = event->pos();

    horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
    verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
    event->accept();
  } else {
    QGraphicsView::mouseMoveEvent(event);
  }
}

void MapGraphicsView::mouseReleaseEvent(QMouseEvent *event) {
  if (m_isDragging) {
    m_isDragging = false;
    setCursor(Qt::ArrowCursor);
    event->accept();
  } else {
    QGraphicsView::mouseReleaseEvent(event);
  }
}