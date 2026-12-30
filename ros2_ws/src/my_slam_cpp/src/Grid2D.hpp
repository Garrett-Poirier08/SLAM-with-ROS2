#pragma once

#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

class Grid2D {
public:
    Grid2D(float width, float height, float resolution, float x_origin, float y_origin);

    void manageGrid(int x, int y);
    void addPoint(float x, float y);
    void updatePOS(float x, float y);

    int getColumns() const;
    int getRows() const;
    float getResolution() const;
    float getOriginX() const;
    float getOriginY() const;
    std::vector<int8_t> toOccupancyData() const;

private:
    void resizeGrid(int x, int y);
    std::vector<std::pair<int, int>> drawLine(int x1, int x2, int y1, int y2) const;

    float width;
    float height;
    float resolution;
    float x_pos;
    float y_pos;
    int collomns;
    int rows;
    float current_x_pos = 0.0f;
    float current_y_pos = 0.0f;
    std::vector<std::vector<float>> grid;

    const float Occupied = 0.70f;
    const float Free = 0.20f;
    const float L_OCC_THRESH = std::log(Occupied / (1.0f - Occupied));
    const float L_FREE_THRESH = std::log(Free / (1.0f - Free));
    const float L_MAX = 5.0f;
    const float L_MIN = -5.0f;
};
