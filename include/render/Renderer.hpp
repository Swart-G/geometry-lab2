#ifndef GEOMETRY_LAB2_RENDERER_HPP
#define GEOMETRY_LAB2_RENDERER_HPP

#include <optional>

#include "math/Mat4.hpp"
#include "geometry/mesh.hpp"
#include "render/Canvas.hpp"
#include "render/ScreenVertex.hpp"
#include "render/DepthBuffer.hpp"
#include "render/ClipVertex.hpp"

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

#endif //GEOMETRY_LAB2_RENDERER_HPP
