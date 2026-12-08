#ifndef GEOMETRY_LAB2_CANVAS_HPP
#define GEOMETRY_LAB2_CANVAS_HPP

#include <string>
#include <vector>

#include "math/Mat4.hpp"

struct PixelPoint {
    int x, y;
};

struct Edge {
    int start;
    int end;
};

class Canvas {
public:
    Canvas(int width, int height);
    virtual ~Canvas() = default;

    void clear(char background = ' ');
    void setPixel(PixelPoint point, char symbol = '*');
    void drawLine(PixelPoint start, PixelPoint end, char symbol = '*');

    void print() const;
    void savePGM(const std::string& fileName);

    PixelPoint pointToScreen(const Vec3& vertex, const Mat4& matrix) const;

    int getWidth() const;
    int getHeight() const;

private:
    int _width, _height;
    std::vector<char> pixels;

    static std::vector<PixelPoint> rasterizeLine(PixelPoint start, PixelPoint end);
};



#endif // GEOMETRY_LAB2_CANVAS_HPP
