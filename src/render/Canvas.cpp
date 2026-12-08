#include "render/Canvas.hpp"
#include "geometry/mesh.hpp"

#include <cmath>
#include <fstream>
#include <iostream>

Canvas::Canvas(const int width, const int height) {
    _width = width;
    _height = height;

    for (int i = 0; i < _width * _height; i++) {
        pixels.push_back(' ');
    }
}

void Canvas::clear(const char background) {
    for (int i = 0; i < _width * _height; i++) {
        pixels[i] = background;
    }
}

void Canvas::setPixel(const PixelPoint point, const char symbol) {
    pixels[point.x + point.y * _width] = symbol;
}

std::vector<PixelPoint> Canvas::rasterizeLine(const PixelPoint start, const PixelPoint end) {
    const int stepX = end.x >= start.x ? 1 : -1;
    const int stepY = end.y >= start.y ? 1 : -1;

    std::vector<PixelPoint> linePixels;
    PixelPoint current = start;

    const int diffFirstAxis = std::max(abs(start.x - end.x), abs(start.y - end.y));
    const int diffSecondAxis = std::min(abs(start.x - end.x), abs(start.y - end.y));
    int error = 2 * diffSecondAxis - diffFirstAxis;
    const bool xIsMain = abs(start.x - end.x) >= abs(start.y - end.y);

    linePixels.push_back(start);
    while (current.x != end.x || current.y != end.y) {
        if (error < 0) {
            if (xIsMain) {
                current.x += stepX;
            } else {
                current.y += stepY;
            }

            error += 2 * diffSecondAxis;
        } else if (error >= 0) {
            current.x += stepX;
            current.y += stepY;

            error += 2 * diffSecondAxis - 2 * diffFirstAxis;
        }

        linePixels.push_back(current);
    }

    return linePixels;
}

void Canvas::drawLine(const PixelPoint start, const PixelPoint end, const char symbol) {
    std::vector<PixelPoint> linePixels = rasterizeLine(start, end);

    for (PixelPoint& linePixel : linePixels) {
        pixels[linePixel.x + linePixel.y * _width] = symbol;
    }
}

void Canvas::print() const {
    for (int y = 0; y < _height; y++) {
        for (int x = 0; x < _width; x++) {
            std::cout << pixels[x + y * _width];
        }
        std::cout << std::endl;
    }
}

PixelPoint Canvas::pointToScreen(const Vec3& vertex, const Mat4& matrixProjection) const {
    const Vec4 point{vertex.x, vertex.y, vertex.z, 1.0f};
    const Vec4 clip = matrixProjection * point;

    const float ndcX = clip.x / clip.w;
    const float ndcY = clip.y / clip.w;

    const int pixelX = std::lround((ndcX + 1.0f) * 0.5f * (_width - 1));
    const int pixelY = std::lround((1.0f - ndcY) * 0.5f * (_height - 1));

    return PixelPoint{.x = pixelX, .y = pixelY};
}

int Canvas::getHeight() const {
    return _height;
}

int Canvas::getWidth() const {
    return _width;
}

void Canvas::savePGM(const std::string& fileName) {
    std::ofstream out(fileName);
    if (!out) {
        throw std::runtime_error("Cannot open file for writing: " + fileName);
    }

    out << "P2\n" << _width << ' ' << _height << "\n255\n";

    for (int y = 0; y < _height; y++) {
        for (int x = 0; x < _width; x++) {
            const char pixel = pixels[x + y * _width];
            out << (pixel == ' ' ? 0 : 255) << ' ';
        }
        out << '\n';
    }
}
