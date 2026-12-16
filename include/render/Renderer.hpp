#ifndef GEOMETRY_LAB2_RENDERER_HPP
#define GEOMETRY_LAB2_RENDERER_HPP

#include <functional>
#include <optional>

#include "math/Mat4.hpp"
#include "geometry/mesh.hpp"
#include "render/Canvas.hpp"
#include "render/ScreenVertex.hpp"
#include "render/DepthBuffer.hpp"
#include "render/ClipVertex.hpp"
#include "render/Color.hpp"

enum class Shading { Flat, Gouraud, Phong };

class Renderer {
public:
    Renderer(Canvas& canvas);
    virtual ~Renderer() = default;

    void drawWireFrame(
        const Mesh& mesh,
        const Mat4& model,
        const Mat4& view,
        const Mat4& projection,
        PixelColor color = {255, 255, 255}
    ) const;

    void drawSolid(const Mesh& mesh, const Mat4& model,
    const Mat4& view, const Mat4& projection,
    bool cullBackFaces = true, Shading shading = Shading::Flat,
    std::optional<Vec3> cameraPosition = std::nullopt);

    std::optional<ScreenVertex> projectionVertex(
        const Vec3& vertex,
        const Mat4& mvp
    ) const;

    void clearDepth();


private:
    Canvas& canvas;
    DepthBuffer depthBuffer;
    static ClipVertex toClipSpace(const Vec3& vertex, const Mat4& mvp);
    ScreenVertex clipToScreen(const ClipVertex& vertex) const;
};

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

#endif //GEOMETRY_LAB2_RENDERER_HPP
