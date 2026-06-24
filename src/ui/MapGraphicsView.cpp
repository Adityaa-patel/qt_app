#include "MapGraphicsView.h"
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

  // Setup the view to handle your CSS-like transforms cleanly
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

  // Remove scrollbars so it acts like a static div map container
  setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  setAlignment(Qt::AlignLeft | Qt::AlignTop); // Crucial for manual zoom math
  setFrameShape(QFrame::NoFrame);
}

void MapGraphicsView::updateMap(const QString &mapName, bool isUpperView,
                                double offsetX, double offsetY, double zoom) {
  currentIsUpperView = isUpperView;

  // 1. Load Textures (Only if map changed)
  if (currentMapName != mapName) {
    currentMapName = mapName;

    // Clear existing players on map switch
    qDeleteAll(m_playerItems);
    m_playerItems.clear();

    // Use the absolute path to the map directory in workspace
    QString basePath = "/home/useryay/Projects/scrap/src_code/src/qt_app/map/";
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

  // 2. Handle Layering and Dimming (Equivalent to your CSS classes)
  if (isUpperView) {
    // Upper view active: Lower is dim and underneath, Upper is bright and on
    // top
    lowerMapItem->setZValue(0);
    lowerMapItem->setOpacity(0.4); // Dimmed

    upperMapItem->setZValue(1);
    upperMapItem->setOpacity(1.0); // Fullbright
  } else {
    // Lower view active: Upper is dim and underneath, Lower is bright and on
    // top
    upperMapItem->setZValue(0);
    upperMapItem->setOpacity(0.4); // Dimmed

    lowerMapItem->setZValue(1);
    lowerMapItem->setOpacity(1.0); // Fullbright
  }

  // 3. Apply zoom transform using native Qt pipeline
  // Only apply the initial zoom on first load; after that zoom/pan is handled by event handlers
  if (!m_initialTransformApplied) {
    resetTransform();
    scale(zoom, zoom);
    m_zoomFactor = zoom;
    m_initialTransformApplied = true;
  }
}

QPointF MapGraphicsView::mapToRadar(const QString &mapName, double worldX,
                                    double worldY) {
  // Default values if map name is unrecognized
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

  // Raycast up to 3000 pixels
  while (length < 3000.0) {
    int px = static_cast<int>(x);
    int py = static_cast<int>(y);

    // Bounds check
    if (px < 0 || px >= m_mapMask.width() || py < 0 ||
        py >= m_mapMask.height()) {
      break;
    }

    // Check transparency (alpha < 10 to account for antialiased edges)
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
  // Hide all items first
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

void MapGraphicsView::wheelEvent(QWheelEvent *event) {
  const double zoomInFactor = 1.15;
  const double zoomOutFactor = 1.0 / zoomInFactor;
  double factor;

  if (event->angleDelta().y() > 0) {
    factor = zoomInFactor;
  } else {
    factor = zoomOutFactor;
  }

  // Clamp check
  double newZoom = m_zoomFactor * factor;
  if (newZoom < 0.1 || newZoom > 10.0) return;
  m_zoomFactor = newZoom;

  // AnchorUnderMouse handles zoom-to-pointer automatically
  scale(factor, factor);
}

void MapGraphicsView::mousePressEvent(QMouseEvent *event) {
  if ((event->button() == Qt::LeftButton && (event->modifiers() & Qt::ControlModifier)) ||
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

    // Pan by adjusting scrollbar values (works reliably with AnchorUnderMouse)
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