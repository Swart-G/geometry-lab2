#ifndef GEOMETRY_LAB2_CANVAS_HPP
#define GEOMETRY_LAB2_CANVAS_HPP

#include <span>
#include <string>
#include <vector>
#include <cstdint>

#include "math/Mat4.hpp"

struct PixelPoint {
    int x, y;
};

struct PixelColor {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    std::uint8_t a = 255;
};

struct Edge {
    int start;
    int end;
};

class Canvas {
public:
    Canvas(int width, int height);
    virtual ~Canvas() = default;

    void clear(PixelColor background = {0, 0, 0});
    void setPixel(PixelPoint point, PixelColor pixel = {255, 255, 255});
    void drawLine(PixelPoint start, PixelPoint end, PixelColor pixel = {255, 255, 255});

    void print() const;
    void savePGM(const std::string& fileName) const;

    PixelPoint pointToScreen(const Vec3& vertex, const Mat4& matrix) const;

    int getWidth() const;
    int getHeight() const;

    std::span<const PixelColor> pixelsView() const;

private:
    int _width, _height;
    std::vector<PixelColor> pixels;

    static std::vector<PixelPoint> rasterizeLine(PixelPoint start, PixelPoint end);
};


#endif // GEOMETRY_LAB2_CANVAS_HPP
