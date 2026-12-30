#include "Grid2D.hpp"

#include <algorithm>
#include <cmath>

Grid2D::Grid2D(float width, float height, float resolution, float x_origin, float y_origin) {
    this->width = width;
    this->height = height;
    this->resolution = resolution;
    this->x_pos = x_origin;
    this->y_pos = y_origin;
    collomns = std::max(1, static_cast<int>(std::ceil(width / resolution)));
    rows = std::max(1, static_cast<int>(std::ceil(height / resolution)));
    grid.resize(rows, std::vector<float>(collomns, 0.0f));
}

void Grid2D::manageGrid(int x, int y) {
    if (!(x >= 0 && x < collomns && y >= 0 && y < rows)) {
        resizeGrid(x, y);
    }
}

/**
 * addPoint takes a world (x, y) laser hit in meters, marks that cell occupied,
 * and raytraces free space from the robot's current position up to the hit.
 */
void Grid2D::addPoint(float x, float y) {
    int pointX = static_cast<int>(std::floor((x - x_pos) / resolution)); // column
    int pointY = static_cast<int>(std::floor((y - y_pos) / resolution)); // row
    manageGrid(pointX, pointY);

    int robotX = static_cast<int>(std::floor((current_x_pos - x_pos) / resolution));
    int robotY = static_cast<int>(std::floor((current_y_pos - y_pos) / resolution));
    manageGrid(robotX, robotY);

    // checks indices in case x_pos or y_pos shifted during resize
    pointX = std::clamp(static_cast<int>(std::floor((x - x_pos) / resolution)), 0, collomns - 1);
    pointY = std::clamp(static_cast<int>(std::floor((y - y_pos) / resolution)), 0, rows - 1);
    robotX = std::clamp(static_cast<int>(std::floor((current_x_pos - x_pos) / resolution)), 0, collomns - 1);
    robotY = std::clamp(static_cast<int>(std::floor((current_y_pos - y_pos) / resolution)), 0, rows - 1);

    grid[pointY][pointX] = std::min(grid[pointY][pointX] + L_OCC_THRESH, L_MAX);

    for (const auto& cell : drawLine(robotX, pointX, robotY, pointY)) {
        grid[cell.second][cell.first] = std::max(grid[cell.second][cell.first] + L_FREE_THRESH, L_MIN);
    }
}
/**
 * resizes the opacity grid if the lidar scans outside the initally defined grid 
 */
void Grid2D::resizeGrid(int x, int y) {
    const int margin = 20;

    if (x < 0) {
        int pad = -x + margin;
        for (auto& row : grid) {
            row.insert(row.begin(), pad, 0.0f);
        }
        collomns += pad;
        x_pos -= pad * resolution;
    } else if (x >= collomns) {
        int new_cols = x + 1 + margin;
        for (auto& row : grid) {
            row.resize(new_cols, 0.0f);
        }
        collomns = new_cols;
    }

    if (y < 0) {
        int pad = -y + margin;
        grid.insert(grid.begin(), pad, std::vector<float>(collomns, 0.0f));
        rows += pad;
        y_pos -= pad * resolution;
    } else if (y >= rows) {
        int new_rows = y + 1 + margin;
        grid.resize(new_rows, std::vector<float>(collomns, 0.0f));
        rows = new_rows;
    }

    width = collomns * resolution;
    height = rows * resolution;
}

/**
 * Implements Bresenham's line algorithm to find all free-space cells a LiDAR ray
 * passes through from the robot (x1, y1) up to but excluding the hit cell (x2, y2).
 * @returns vector of (col, row) pairs
 */
std::vector<std::pair<int, int>> Grid2D::drawLine(int x1, int x2, int y1, int y2) const {
    std::vector<std::pair<int, int>> pixels;

    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);
    pixels.reserve(std::max(dx, dy));

    int sx = (x1 > x2) ? -1 : 1;
    int sy = (y1 > y2) ? -1 : 1;

    int x = x1;
    int y = y1;

    if (dx >= dy) {
        int p = 2 * dy - dx;
        while (x != x2) {
            pixels.emplace_back(x, y);
            if (p >= 0) {
                y += sy;
                p -= 2 * dx;
            }
            x += sx;
            p += 2 * dy;
        }
    } else {
        int p = 2 * dx - dy;
        while (y != y2) {
            pixels.emplace_back(x, y);
            if (p >= 0) {
                x += sx;
                p -= 2 * dy;
            }
            y += sy;
            p += 2 * dx;
        }
    }

    return pixels;
}

void Grid2D::updatePOS(float x, float y) {
    current_x_pos = x;
    current_y_pos = y;
}

int Grid2D::getColumns() const {
    return collomns;
}

int Grid2D::getRows() const {
    return rows;
}

float Grid2D::getResolution() const {
    return resolution;
}

float Grid2D::getOriginX() const {
    return x_pos;
}

float Grid2D::getOriginY() const {
    return y_pos;
}

std::vector<int8_t> Grid2D::toOccupancyData() const {
    std::vector<int8_t> data(static_cast<size_t>(rows) * static_cast<size_t>(collomns), -1);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < collomns; ++c) {
            float log_odds = grid[r][c];
            if (log_odds == 0.0f) {
                data[static_cast<size_t>(r) * collomns + c] = -1;
            } else {
                float prob = 1.0f / (1.0f + std::exp(-log_odds));
                int val = static_cast<int>(std::round(prob * 100.0f));
                data[static_cast<size_t>(r) * collomns + c] =
                    static_cast<int8_t>(std::clamp(val, 0, 100));
            }
        }
    }
    return data;
}
