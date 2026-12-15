#ifndef GEOMETRY_LAB2_RASTERIZER_HPP
#define GEOMETRY_LAB2_RASTERIZER_HPP

#include <optional>
#include <array>
#include <functional>

#include "render/ScreenVertex.hpp"
#include "render/Color.hpp"

class Canvas;
class DepthBuffer;
struct PixelColor;

class TriangleRasterizer {
public:
    struct Barycentric {
        float a, b, c;
    };

    using PixelShader = std::function<PixelColor(const Barycentric&)>;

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

    static void fillTriangleInterpolated(
        Canvas& canvas, const ScreenVertex& a,
        const ScreenVertex& b, const ScreenVertex& c,
        const std::array<Color, 3>& vertexColors,
        DepthBuffer* depthBuffer = nullptr);

    static void fillTriangleShaded(
        Canvas& canvas, const ScreenVertex& a,
        const ScreenVertex& b, const ScreenVertex& c,
        const PixelShader& shader, DepthBuffer* depthBuffer = nullptr);

private:
    static void fillTriangleImpl(
        Canvas& canvas, const ScreenVertex& a,
        const ScreenVertex& b, const ScreenVertex& c,
        PixelColor color, const PixelShader* shader,
        DepthBuffer* depthBuffer);
};

#endif //GEOMETRY_LAB2_RASTERIZER_HPP
