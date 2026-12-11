#include "render/Canvas.hpp"
#include "geometry/mesh.hpp"

#include <cmath>
#include <fstream>
#include <iostream>

Canvas::Canvas(const int width, const int height) {
    _width = width;
    _height = height;

    for (int i = 0; i < _width * _height; i++) {
        pixels.push_back(PixelColor{0, 0, 0, 0});
    }
}

void Canvas::clear(const PixelColor background) {
    for (int i = 0; i < _width * _height; i++) {
        pixels[i] = background;
    }
}

void Canvas::setPixel(const PixelPoint point, const PixelColor pixel) {
    if (point.x < 0 || point.x >= _width ||
        point.y < 0 || point.y >= _height) {
        return;
    }

    const auto index = static_cast<int>(point.y * _width + point.x);
    pixels[index] = pixel;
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

void Canvas::drawLine(const PixelPoint start, const PixelPoint end, const PixelColor pixel) {
    std::vector<PixelPoint> linePixels = rasterizeLine(start, end);

    for (PixelPoint& linePixel : linePixels) {
        setPixel(linePixel, pixel);
    }
}

void Canvas::print() const {
    for (int y = 0; y < _height; y++) {
        for (int x = 0; x < _width; x++) {
            const PixelColor& pixel = pixels[y * _width + x];
            std::cout << (pixel.a == 0 ? ' ' : '*');
        }
        std::cout << std::endl;
    }
}

int Canvas::getHeight() const {
    return _height;
}

int Canvas::getWidth() const {
    return _width;
}

void Canvas::savePGM(const std::string& fileName) const {
    std::ofstream out(fileName);
    if (!out) {
        throw std::runtime_error("Cannot open file for writing: " + fileName);
    }

    out << "P2\n" << _width << ' ' << _height << "\n255\n";

    for (int y = 0; y < _height; y++) {
        for (int x = 0; x < _width; x++) {
            const PixelColor& pixel = pixels[y * _width + x];
            out << static_cast<int>(pixel.r) << ' ';
        }
        out << '\n';
    }
}

std::span<const PixelColor> Canvas::pixelsView() const {
    return pixels;
}
