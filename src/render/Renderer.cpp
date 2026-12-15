#include "render/Renderer.hpp"
#include "render/TriangleRasterizer.hpp"

#include <cmath>
#include <array>
#include <vector>
#include <algorithm>

namespace {
    struct NearPolygon {
        std::array<ClipVertex, 4> vertices{};
        std::size_t count = 0;
    };

    bool isFinite(const Vec4 &p) {
        return std::isfinite(p.x) && std::isfinite(p.y) &&
               std::isfinite(p.z) && std::isfinite(p.w);
    }

    bool canProject(const ClipVertex &vertex) {
        const Vec4 &p = vertex.position;
        return isFinite(p) && p.w > 0.0f &&
               p.x >= -p.w && p.x <= p.w &&
               p.y >= -p.w && p.y <= p.w &&
               p.z >= 0.0f && p.z <= p.w;
    }

    ClipVertex nearIntersection(const Vec4 &inside, const Vec4 &outside) {
        const double t = static_cast<double>(inside.z) / (static_cast<double>(inside.z) - outside.z);

        return ClipVertex(Vec4(
            static_cast<float>(std::lerp(inside.x, outside.x, t)),
            static_cast<float>(std::lerp(inside.y, outside.y, t)),
            0.0f,
            static_cast<float>(std::lerp(inside.w, outside.w, t))
        ));
    }

    NearPolygon clipAgainstNearPlane(const std::array<ClipVertex, 3> &triangle) {
        NearPolygon result;
        for (const ClipVertex &vertex: triangle) {
            if (!isFinite(vertex.position)) {
                return result;
            }
        }

        ClipVertex previous = triangle.back();
        for (const ClipVertex &current: triangle) {
            const Vec4 &start = previous.position;
            const Vec4 &end = current.position;

            if (start.z > 0.0f && end.z < 0.0f) {
                result.vertices[result.count++] = nearIntersection(start, end);
            } else if (start.z < 0.0f && end.z > 0.0f) {
                result.vertices[result.count++] = nearIntersection(end, start);
            }

            if (end.z >= 0.0f) {
                result.vertices[result.count++] = current;
            }

            previous = current;
        }

        return result;
    }
}

Renderer::Renderer(Canvas &canvas) : canvas(canvas), depthBuffer(canvas) {
}

ClipVertex Renderer::toClipSpace(const Vec3 &vertex, const Mat4 &mvp) {
    return ClipVertex(mvp * Vec4(vertex.x, vertex.y, vertex.z, 1.0f));
}

ScreenVertex Renderer::clipToScreen(const ClipVertex &vertex) const {
    const Vec4 &clip = vertex.position;
    const float ndcX = clip.x / clip.w;
    const float ndcY = clip.y / clip.w;
    const float ndcZ = clip.z / clip.w;

    return ScreenVertex(
        (ndcX + 1.0f) * 0.5f * (canvas.getWidth() - 1),
        (1.0f - ndcY) * 0.5f * (canvas.getHeight() - 1),
        ndcZ
    );
}

std::optional<ScreenVertex> Renderer::projectionVertex(const Vec3 &vertex, const Mat4 &mvp) const {
    const ClipVertex clipVertex = toClipSpace(vertex, mvp);
    if (!canProject(clipVertex)) {
        return std::nullopt;
    }

    return clipToScreen(clipVertex);
}

void Renderer::drawWireFrame(const Mesh &mesh, const Mat4 &model, const Mat4 &view, const Mat4 &projection,
                             PixelColor color) const {
    const Mat4 &mvp = projection * view * model;

    std::vector<std::optional<ScreenVertex> > projected;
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
        const Triangle &triangle = mesh.getTriangle(i);

        for (std::size_t j = 0; j < triangle.corners.size(); j++) {
            const auto &start = projected[triangle.corners[j].vertexIndex];
            const auto &end = projected[triangle.corners[(j + 1) % 3].vertexIndex];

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

void Renderer::drawSolid(const Mesh &mesh, const Mat4 &model, const Mat4 &view, const Mat4 &projection,
                         bool cullBackFaces) {
    const Mat4 &mvp = projection * view * model;

    std::vector<ClipVertex> clipVertices;
    clipVertices.reserve(mesh.getVertexCount());
    for (std::size_t i = 0; i < mesh.getVertexCount(); i++) {
        clipVertices.push_back(toClipSpace(mesh.getVertex(i), mvp));
    }

    const std::array<PixelColor, 6> colors{
        {
            {226, 94, 78}, {67, 151, 221},
            {190, 118, 212}, {66, 190, 139},
            {245, 196, 84}, {206, 126, 91}
        }
    };

    for (std::size_t i = 0; i < mesh.getTriangleCount(); i++) {
        const Triangle triangle = mesh.getTriangle(i);
        const NearPolygon polygon = clipAgainstNearPlane({
            {
                clipVertices[triangle.corners[0].vertexIndex],
                clipVertices[triangle.corners[1].vertexIndex],
                clipVertices[triangle.corners[2].vertexIndex],
            }
        });

        if (polygon.count < 3 || !std::all_of(polygon.vertices.begin(),
                                              polygon.vertices.begin() + polygon.count, canProject)) {
            continue;
                                              }
        std::array<ScreenVertex, 4> screenVertices;
        for (std::size_t j = 0; j < polygon.count; ++j) {
            screenVertices[j] = clipToScreen(polygon.vertices[j]);
        }

        const PixelColor color = colors[triangle.corners[0].normalIndex % colors.size()];
        const ScreenVertex &a = screenVertices[0];
        for (std::size_t j = 1; j + 1 < polygon.count; ++j) {
            const ScreenVertex &b = screenVertices[j];
            const ScreenVertex &c = screenVertices[j + 1];

            if (cullBackFaces && TriangleRasterizer::signedArea2(a, b, c) >= 0.0f) {
                continue;
            }

            TriangleRasterizer::fillTriangle(canvas, a, b, c, color, &depthBuffer);
        }
    }
}

void Renderer::clearDepth() {
    depthBuffer.clear();
}
