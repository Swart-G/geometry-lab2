#include "render/Renderer.hpp"
#include "render/TriangleRasterizer.hpp"

#include <cmath>
#include <array>
#include <vector>

Renderer::Renderer(Canvas& canvas) : canvas(canvas) {
}

std::optional<ScreenVertex> Renderer::projectionVertex(const Vec3 &vertex, const Mat4 &mvp) const {
    const Vec4 clip = mvp * Vec4(vertex.x, vertex.y, vertex.z, 1.0f);

    if (!std::isfinite(clip.x) ||
        !std::isfinite(clip.y) ||
        !std::isfinite(clip.z) ||
        !std::isfinite(clip.w) ||
        clip.w <= 0.0f) {
        return std::nullopt;
    }

    if (clip.x < -clip.w ||
        clip.x > clip.w ||

        clip.y < -clip.w ||
        clip.y > clip.w ||

        clip.z < -clip.w ||
        clip.z > clip.w) {
        return std::nullopt;
    }

    const float ndcX = clip.x / clip.w;
    const float ndcY = clip.y / clip.w;
    const float ndcZ = clip.z / clip.w;

    return ScreenVertex(
        (ndcX + 1.0f) * 0.5f * (canvas.getWidth() - 1),
        (1.0f - ndcY) * 0.5f * (canvas.getHeight() - 1),
        ndcZ
        );
}

void Renderer::drawWireFrame(const Mesh& mesh, const Mat4 &model, const Mat4 &view, const Mat4 &projection, PixelColor color) {
    const Mat4& mvp = projection * view * model;

    std::vector<std::optional<ScreenVertex>> projected;
    for (std::size_t i = 0; i < mesh.getVertexCount(); i++) {
        projected.push_back(projectionVertex(mesh.getVertex(i), mvp));
    }

    const auto toPixel = [](const ScreenVertex &vertex) {
        return PixelPoint{
            static_cast<int>(std::lround(vertex.x)),
            static_cast<int>(std::lround(vertex.y))
        };
    };

    for (std::size_t i = 0; i < mesh.getTriangleCount(); i++) {
        const Triangle& triangle = mesh.getTriangle(i);

        for (std::size_t j = 0; j < triangle.corners.size() ; j++) {
            const auto& start = projected[triangle.corners[j].vertexIndex];
            const auto& end = projected[triangle.corners[(j + 1) % 3].vertexIndex];

            if (start && end) {
                canvas.drawLine(
                    toPixel(*start),
                    toPixel(*end),
                    color
                );
            }
        }
    }
}

void Renderer::drawSolid(const Mesh &mesh, const Mat4 &model, const Mat4 &view, const Mat4 &projection) {
    const Mat4& mvp = projection * view * model;

    std::vector<std::optional<ScreenVertex>> projected;
    projected.reserve(mesh.getVertexCount());
    for (std::size_t i = 0; i < mesh.getVertexCount(); i++) {
        projected.push_back(projectionVertex(mesh.getVertex(i), mvp));
    }

    const std::array<PixelColor, 6> colors{{
        {226, 94, 78}, {67, 151, 221},
        {190, 118, 212}, {66, 190, 139},
        {245, 196, 84}, {206, 126, 91}
    }};

    for (std::size_t i = 0; i < mesh.getTriangleCount(); i++) {
        const Triangle triangle = mesh.getTriangle(i);
        const std::optional<ScreenVertex>& a = projected[triangle.corners[0].vertexIndex];
        const std::optional<ScreenVertex>& b = projected[triangle.corners[1].vertexIndex];
        const std::optional<ScreenVertex>& c = projected[triangle.corners[2].vertexIndex];

        if (!a || !b || !c) {
            continue;
        }
        if (TriangleRasterizer::signedArea2(*a, *b, *c) >= 0.0f) {
            continue;
        }

        const PixelColor color = colors[triangle.corners[0].normalIndex % colors.size()];
        TriangleRasterizer::fillTriangle(canvas, *a, *b, *c, color);


    }
}
