#ifndef GEOMETRY_LAB2_RENDERER_HPP
#define GEOMETRY_LAB2_RENDERER_HPP

#include <optional>

#include "geometry/mesh.hpp"
#include "render/Canvas.hpp"
#include "render/ScreenVertex.hpp"
#include "math/Mat4.hpp"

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
    );

    void drawSolid(const Mesh& mesh, const Mat4& model,
        const Mat4& view, const Mat4& projection);

    std::optional<ScreenVertex> projectionVertex(
        const Vec3& vertex,
        const Mat4& mvp
    ) const;

private:
    Canvas& canvas;
};

#endif //GEOMETRY_LAB2_RENDERER_HPP
