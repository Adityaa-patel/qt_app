#include <iostream>
#include <vector>
#include <cmath>

struct PlayerFrameData { double x, y; };

int main() {
    std::vector<PlayerFrameData> points;
    // T spawn point
    points.push_back({-154.0, -1503.1});
    // CT spawn point
    points.push_back({-560.0, 2192.0});

    double pos_x = -2796;
    double pos_y = 3328;
    double scale = 5.22;
    int GRID_SIZE = 128;
    double cellW = 1024.0 / GRID_SIZE; // 8.0
    double cellH = 1024.0 / GRID_SIZE; // 8.0

    for (auto p : points) {
        double u = (p.x - pos_x) / scale;
        double v = (pos_y - p.y) / scale;
        
        int col = static_cast<int>(u / cellW);
        int row = static_cast<int>(v / cellH);
        std::cout << "World: " << p.x << ", " << p.y 
                  << " -> Image: " << u << ", " << v 
                  << " -> Grid: " << col << ", " << row << std::endl;
    }
    return 0;
}
