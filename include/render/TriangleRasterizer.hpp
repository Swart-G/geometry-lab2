#ifndef GEOMETRY_LAB2_RASTERIZER_HPP
#define GEOMETRY_LAB2_RASTERIZER_HPP

#include <optional>

#include "render/ScreenVertex.hpp"

class Canvas;
class DepthBuffer;
struct PixelColor;

class TriangleRasterizer {
public:
    struct Barycentric {
        float a, b, c;
    };

    struct BoundingBox {
        int minX, minY;
        int maxX, maxY;
    };

    static float signedArea2(
        const ScreenVertex& a,
        const ScreenVertex& b,
        const ScreenVertex& c);

    static std::optional<Barycentric> barycentric(
        const ScreenVertex& a, const ScreenVertex& b,
        const ScreenVertex& c, const ScreenVertex& p);

    static bool containsPoint(
        const ScreenVertex& a, const ScreenVertex& b,
        const ScreenVertex& c, const ScreenVertex& p);

    static std::optional<BoundingBox> boundingBox(
        const ScreenVertex& a, const ScreenVertex& b,
        const ScreenVertex& c, const Canvas& canvas);

    static void fillTriangle(
        Canvas& canvas, const ScreenVertex& a,
        const ScreenVertex& b,
        const ScreenVertex& c,
        PixelColor color,
        DepthBuffer* depthBuffer = nullptr);

};

#endif //GEOMETRY_LAB2_RASTERIZER_HPP
