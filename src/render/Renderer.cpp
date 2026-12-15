#include "render/Renderer.hpp"
#include "render/TriangleRasterizer.hpp"
#include "render/Material.hpp"
#include "render/DirectionalLight.hpp"

#include <cmath>
#include <array>
#include <vector>
#include <algorithm>
#include <span>
#include <stdexcept>
#include <cstdint>

namespace {

    bool isFinite(const Vec4& p) {
        return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && std::isfinite(p.w);
    }

    bool canProject(const ClipVertex& vertex) {
        const Vec4& p = vertex.position;
        return isFinite(p) && p.w > 0.0f && p.x >= -p.w && p.x <= p.w && p.y >= -p.w && p.y <= p.w && p.z >= 0.0f &&
            p.z <= p.w;
    }

    Color shadeNormal(const Vec3& localNormal, const Mat4& model,
                      const Material& material, const DirectionalLight& light,
                      float ambientIntensity) {
        const Vec4 transformedNormal =
            model * Vec4{localNormal.x, localNormal.y, localNormal.z, 0.0f};
        const Vec3 worldNormal =
            Vec3{transformedNormal.x, transformedNormal.y, transformedNormal.z}.normalized();

        const float lambert = std::max(0.0f, worldNormal.dot(light.directionToLight));
        const Color ambient = material.baseColor * ambientIntensity;
        const Color diffuse = (material.baseColor * light.color) * (lambert * light.intensity);
        return ambient + diffuse;
    }

    enum class ClipPlane {
        Near,
        Right,
        Left,
        Top,
        Bottom,
        Far
    };

    double planeValue(const Vec4& position, ClipPlane plane) {
        const double w = position.w;
        switch (plane) {
        case ClipPlane::Near:   return position.z;
        case ClipPlane::Right:  return w - position.x;
        case ClipPlane::Left:   return w + position.x;
        case ClipPlane::Top:    return w - position.y;
        case ClipPlane::Bottom: return w + position.y;
        case ClipPlane::Far:    return w - position.z;
        }
        throw std::logic_error("Unknown clip plane");
    }

    ClipVertex intersectPlane(const ClipVertex& insideVertex, const ClipVertex& outsideVertex,
                          double insideValue, double outsideValue, ClipPlane plane) {
        const Vec4& inside = insideVertex.position;
        const Vec4& outside = outsideVertex.position;

        const double t = insideValue / (insideValue - outsideValue);
        Vec4 position(static_cast<float>(std::lerp(inside.x, outside.x, t)),
                      static_cast<float>(std::lerp(inside.y, outside.y, t)),
                      static_cast<float>(std::lerp(inside.z, outside.z, t)),
                      static_cast<float>(std::lerp(inside.w, outside.w, t)));

        switch (plane) {
        case ClipPlane::Near:   position.z = 0.0f;        break;
        case ClipPlane::Right:  position.x = position.w;  break;
        case ClipPlane::Left:   position.x = -position.w; break;
        case ClipPlane::Top:    position.y = position.w;  break;
        case ClipPlane::Bottom: position.y = -position.w; break;
        case ClipPlane::Far:    position.z = position.w;  break;
        }

        const float factor = static_cast<float>(t);
        const Color color = insideVertex.color * (1.0f - factor) + outsideVertex.color * factor;
        return {position, color};
    }

    std::vector<ClipVertex> clipAgainstPlane(std::span<const ClipVertex> polygon, ClipPlane plane) {
        if (polygon.empty() ||
            !std::ranges::all_of(polygon, [](const ClipVertex& vertex) { return isFinite(vertex.position); })) {
            return {};
        }

        std::vector<ClipVertex> result;
        result.reserve(polygon.size() + 1);

        ClipVertex previous = polygon.back();
        double previousValue = planeValue(previous.position, plane);

        for (const ClipVertex& current : polygon) {
            const double currentValue = planeValue(current.position, plane);

            if (previousValue > 0.0 && currentValue < 0.0) {
                result.push_back(
                    intersectPlane(previous, current, previousValue, currentValue, plane));
            } else if (previousValue < 0.0 && currentValue > 0.0) {
                result.push_back(
                    intersectPlane(current, previous, currentValue, previousValue, plane));
            }

            if (currentValue >= 0.0) {
                result.push_back(current);
            }

            previous = current;
            previousValue = currentValue;
        }

        return result;
    }
} // namespace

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

    return ScreenVertex((ndcX + 1.0f) * 0.5f * (canvas.getWidth() - 1),
                        (1.0f - ndcY) * 0.5f * (canvas.getHeight() - 1),
                        ndcZ, 1.0f / clip.w);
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

void Renderer::drawSolid(const Mesh& mesh, const Mat4& model, const Mat4& view, const Mat4& projection,
                         bool cullBackFaces, Shading shading) {
    const bool gouraud = shading == Shading::Gouraud;
    const Mat4& mvp = projection * view * model;

    std::vector<ClipVertex> clipVertices;
    clipVertices.reserve(mesh.getVertexCount());
    for (std::size_t i = 0; i < mesh.getVertexCount(); i++) {
        clipVertices.push_back(toClipSpace(mesh.getVertex(i), mvp));
    }

    std::array<Material, 6> materials{{
        Material{{226.0f / 255.0f,  94.0f / 255.0f,  78.0f / 255.0f}},
        Material{{ 67.0f / 255.0f, 151.0f / 255.0f, 221.0f / 255.0f}},
        Material{{190.0f / 255.0f, 118.0f / 255.0f, 212.0f / 255.0f}},
        Material{{ 66.0f / 255.0f, 190.0f / 255.0f, 139.0f / 255.0f}},
        Material{{245.0f / 255.0f, 196.0f / 255.0f,  84.0f / 255.0f}},
        Material{{206.0f / 255.0f, 126.0f / 255.0f,  91.0f / 255.0f}},
    }};

    const DirectionalLight light{
        Vec3{-1.0f, 2.0f, -2.0f}.normalized(),
        Color{1.0f, 1.0f, 1.0f},
        0.8f
    };
    float ambientIntensity = 0.2f;

    for (std::size_t i = 0; i < mesh.getTriangleCount(); i++) {
        const Triangle triangle = mesh.getTriangle(i);
        const std::uint32_t normalIndex = triangle.faceNormalIndex;
        const Material& material = materials[normalIndex % materials.size()];
        std::array<ClipVertex, 3> input;
        for (std::size_t j = 0; j < input.size(); ++j) {
            const Corner& corner = triangle.corners[j];
            input[j] = clipVertices[corner.vertexIndex];
            if (gouraud) {
                input[j].color = shadeNormal(mesh.getNormal(corner.normalIndex),
                                             model, material, light, ambientIntensity);
            }
        }

        std::vector<ClipVertex> polygon = clipAgainstPlane(input, ClipPlane::Near);
        std::array<ClipPlane, 5> remainingPlanes{
            ClipPlane::Right,
            ClipPlane::Left,
            ClipPlane::Top,
            ClipPlane::Bottom,
            ClipPlane::Far
        };

        for (const ClipPlane plane : remainingPlanes) {
            if (polygon.size() < 3) {
                break;
            }
            polygon = clipAgainstPlane(polygon, plane);
        }

        if (polygon.size() < 3 || !std::ranges::all_of(polygon, canProject)) {
            continue;
        }

        std::vector<ScreenVertex> screenVertices;
        screenVertices.reserve(polygon.size());
        for (const ClipVertex& vertex : polygon) {
            screenVertices.push_back(clipToScreen(vertex));
        }

        const PixelColor color = gouraud
            ? PixelColor{}
            : shadeNormal(mesh.getNormal(normalIndex), model, material, light,
                          ambientIntensity).toPixelColor();

        const ScreenVertex& a = screenVertices[0];
        for (std::size_t j = 1; j + 1 < screenVertices.size(); ++j) {
            const ScreenVertex& b = screenVertices[j];
            const ScreenVertex& c = screenVertices[j + 1];

            if (cullBackFaces && TriangleRasterizer::signedArea2(a, b, c) >= 0.0f) {
                continue;
            }

            if (gouraud) {
                const std::array<Color, 3> colors{
                    polygon[0].color, polygon[j].color, polygon[j + 1].color
                };
                TriangleRasterizer::fillTriangleInterpolated(canvas, a, b, c, colors, &depthBuffer);
            } else {
                TriangleRasterizer::fillTriangle(canvas, a, b, c, color, &depthBuffer);
            }
        }
    }
}

void Renderer::clearDepth() {
    depthBuffer.clear();
}
