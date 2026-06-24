#include <QCoreApplication>
#include <QImage>
#include <QPainter>
#include <QFile>
#include <QDebug>
#include <cmath>
#include <vector>

struct PlayerFrameData { double x, y; };

QPointF mapToRadar(double worldX, double worldY) {
    double pos_x = -2796;
    double pos_y = 3328;
    double scale = 5.22;
    return QPointF((worldX - pos_x) / scale, (pos_y - worldY) / scale);
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    // T spawn point
    PlayerFrameData t_spawn{-154.0, -1503.1};
    // CT spawn point
    PlayerFrameData ct_spawn{-560.0, 2192.0};
    
    std::vector<PlayerFrameData> points = {t_spawn, ct_spawn};
    
    int GRID_SIZE = 128;
    std::vector<std::vector<double>> m_grid(GRID_SIZE, std::vector<double>(GRID_SIZE, 0.0));
    
    QRectF m_mapBounds(0, 0, 1024, 1024);
    double cellW = 1024.0 / GRID_SIZE;
    double cellH = 1024.0 / GRID_SIZE;
    
    for (const auto& frame : points) {
        QPointF pos = mapToRadar(frame.x, frame.y);
        double px = pos.x();
        double py = pos.y();

        int col = static_cast<int>(px / cellW);
        int row = static_cast<int>(py / cellH);

        if (col >= 0 && col < GRID_SIZE && row >= 0 && row < GRID_SIZE) {
            m_grid[row][col] += 1.0;
        }
    }
    
    // Apply 1 blur pass
    const double kernel[3][3] = {
        {1.0/16, 2.0/16, 1.0/16},
        {2.0/16, 4.0/16, 2.0/16},
        {1.0/16, 2.0/16, 1.0/16}
    };
    std::vector<std::vector<double>> blurred(GRID_SIZE, std::vector<double>(GRID_SIZE, 0.0));
    for (int r = 1; r < GRID_SIZE - 1; ++r) {
        for (int c = 1; c < GRID_SIZE - 1; ++c) {
            double sum = 0.0;
            for (int kr = -1; kr <= 1; ++kr) {
                for (int kc = -1; kc <= 1; ++kc) {
                    sum += m_grid[r + kr][c + kc] * kernel[kr + 1][kc + 1];
                }
            }
            blurred[r][c] = sum;
        }
    }
    m_grid = blurred;
    
    double max_density = 0;
    for (int r = 0; r < GRID_SIZE; ++r) {
        for (int c = 0; c < GRID_SIZE; ++c) {
            if (m_grid[r][c] > max_density) max_density = m_grid[r][c];
        }
    }
    
    QImage img(1024, 1024, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter imgPainter(&img);
    imgPainter.setPen(Qt::NoPen);
    imgPainter.setBrush(QColor(255, 0, 0, 150)); // Red with alpha
    
    for (int r = 0; r < GRID_SIZE; ++r) {
        for (int c = 0; c < GRID_SIZE; ++c) {
            double density = m_grid[r][c];
            if (density < max_density * 0.01) continue;
            imgPainter.drawRect(QRectF(c * cellW - 0.5, r * cellH - 0.5, cellW + 1.0, cellH + 1.0));
        }
    }
    imgPainter.end();
    
    img.save("/home/useryay/Projects/scrap/src_code/src/qt_app/screenshot/cpp_mock_heatmap.png");
    qDebug() << "Saved cpp_mock_heatmap.png";
    return 0;
}
