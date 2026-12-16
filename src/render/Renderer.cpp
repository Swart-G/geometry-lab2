#include "render/Renderer.hpp"
#include "render/Material.hpp"
#include "render/DirectionalLight.hpp"

#include <cmath>
#include <array>
#include <vector>
#include <algorithm>
#include <span>
#include <stdexcept>
#include <cstdint>
#include <functional>

namespace {

    bool isFinite(const Vec4& p) {
        return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && std::isfinite(p.w);
    }

    bool canProject(const ClipVertex& vertex) {
        const Vec4& p = vertex.position;
        return isFinite(p) && p.w > 0.0f && p.x >= -p.w && p.x <= p.w && p.y >= -p.w && p.y <= p.w && p.z >= 0.0f &&
            p.z <= p.w;
    }

    Vec3 transformNormal(const Vec3& localNormal, const Mat4& model) {
        const Vec4 transformedNormal =
            model * Vec4{localNormal.x, localNormal.y, localNormal.z, 0.0f};
        return Vec3{transformedNormal.x, transformedNormal.y, transformedNormal.z}.normalized();
    }

    Color shadeNormal(const Vec3& worldNormal, const Material& material,
                      const DirectionalLight& light, float ambientIntensity) {
        const float lambert = std::max(0.0f, worldNormal.dot(light.directionToLight));
        const Color ambient = material.baseColor * ambientIntensity;
        const Color diffuse = (material.baseColor * light.color) * (lambert * light.intensity);
        return ambient + diffuse;
    }

    Color shadeBlinnPhong(const Vec3& worldNormal, const Vec3& worldPosition,
                          const Vec3& cameraPosition, const Material& material,
                          const DirectionalLight& light, float ambientIntensity) {
        const Color base = shadeNormal(worldNormal, material, light, ambientIntensity);
        if (worldNormal.dot(light.directionToLight) <= 0.0f) {
            return base;
        }

        const Vec3 toCamera = cameraPosition - worldPosition;
        const float viewLength = toCamera.length();
        if (!std::isfinite(viewLength) || viewLength <= 0.0f) {
            return base;
        }

        const Vec3 viewDirection = toCamera / viewLength;
        if (worldNormal.dot(viewDirection) <= 0.0f) {
            return base;
        }

        const Vec3 halfSum = light.directionToLight + viewDirection;
        const float halfLength = halfSum.length();
        if (!std::isfinite(halfLength) || halfLength <= 0.0f) {
            return base;
        }

        const Vec3 halfDirection = halfSum / halfLength;
        const float alignment = std::clamp(worldNormal.dot(halfDirection), 0.0f, 1.0f);
        const float specular = std::pow(alignment, material.shininess) *
                               material.specularStrength * light.intensity;
        return base + light.color * specular;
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
        const Vec3 normal = insideVertex.normal * (1.0f - factor) + outsideVertex.normal * factor;
        const Vec3 worldPosition = insideVertex.worldPosition * (1.0f - factor) +
                                   outsideVertex.worldPosition * factor;
        return {position, color, normal, worldPosition};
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
                         bool cullBackFaces, Shading shading,
                         std::optional<Vec3> cameraPosition) {
    const bool gouraud = shading == Shading::Gouraud;
    const bool phong = shading == Shading::Phong;
    const bool withSpecular = phong && cameraPosition.has_value();
    const Mat4& mvp = projection * view * model;

    std::vector<ClipVertex> clipVertices;
    clipVertices.reserve(mesh.getVertexCount());
    for (std::size_t i = 0; i < mesh.getVertexCount(); i++) {
        const Vec3 localPosition = mesh.getVertex(i);
        ClipVertex vertex = toClipSpace(localPosition, mvp);
        if (withSpecular) {
            const Vec4 world = model * Vec4{localPosition.x, localPosition.y, localPosition.z, 1.0f};
            vertex.worldPosition = {world.x, world.y, world.z};
        }
        clipVertices.push_back(vertex);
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
            Material cornerMaterial = material;
            if (triangle.colors) {
                cornerMaterial.baseColor = (*triangle.colors)[j];
            }
            input[j].color = cornerMaterial.baseColor;
            if (gouraud || phong) {
                input[j].normal = transformNormal(mesh.getNormal(corner.normalIndex), model);
                if (gouraud) {
                    input[j].color = shadeNormal(input[j].normal, cornerMaterial, light, ambientIntensity);
                }
            }
        }

        std::vector<ClipVertex> clipped;
        std::span<const ClipVertex> polygon = input;
        if (!std::ranges::all_of(input, canProject)) {
            constexpr std::array<ClipPlane, 6> planes{
                ClipPlane::Near, ClipPlane::Right, ClipPlane::Left,
                ClipPlane::Top, ClipPlane::Bottom, ClipPlane::Far
            };
            for (const ClipPlane plane : planes) {
                clipped = clipAgainstPlane(polygon, plane);
                polygon = clipped;
                if (polygon.size() < 3) {
                    break;
                }
            }
            if (polygon.size() < 3 || !std::ranges::all_of(polygon, canProject)) {
                continue;
            }
        }

        const Vec3 faceNormal = gouraud ? Vec3{} : transformNormal(mesh.getNormal(normalIndex), model);
        PixelColor color{};
        if (shading == Shading::Flat) {
            Material faceMaterial = material;
            if (triangle.colors) {
                const std::array<Color, 3>& colors = *triangle.colors;
                faceMaterial.baseColor = (colors[0] + colors[1] + colors[2]) * (1.0f / 3.0f);
            }
            color = shadeNormal(faceNormal, faceMaterial, light, ambientIntensity).toPixelColor();
        }

        const ScreenVertex a = clipToScreen(polygon[0]);
        for (std::size_t j = 1; j + 1 < polygon.size(); ++j) {
            const ScreenVertex b = clipToScreen(polygon[j]);
            const ScreenVertex c = clipToScreen(polygon[j + 1]);

            if (cullBackFaces && TriangleRasterizer::signedArea2(a, b, c) >= 0.0f) {
                continue;
            }

            if (gouraud) {
                const std::array<Color, 3> colors{
                    polygon[0].color, polygon[j].color, polygon[j + 1].color
                };
                TriangleRasterizer::fillTriangleInterpolated(canvas, a, b, c, colors, &depthBuffer);
            } else if (phong) {
                const Vec3& normalA = polygon[0].normal;
                const Vec3& normalB = polygon[j].normal;
                const Vec3& normalC = polygon[j + 1].normal;
                TriangleRasterizer::fillTriangleShaded(canvas, a, b, c,
                    [&](const TriangleRasterizer::Barycentric& weights) {
                        const Vec3 normal = normalA * weights.a +
                                            normalB * weights.b +
                                            normalC * weights.c;
                        const float length = normal.length();
                        const Vec3 unitNormal = std::isfinite(length) && length > 0.0f
                            ? normal / length
                            : faceNormal;
                        Material pixelMaterial = material;
                        if (triangle.colors) {
                            pixelMaterial.baseColor = polygon[0].color * weights.a +
                                                      polygon[j].color * weights.b +
                                                      polygon[j + 1].color * weights.c;
                        }
                        if (!withSpecular) {
                            return shadeNormal(unitNormal, pixelMaterial, light, ambientIntensity).toPixelColor();
                        }

                        const Vec3 worldPosition = polygon[0].worldPosition * weights.a +
                                                   polygon[j].worldPosition * weights.b +
                                                   polygon[j + 1].worldPosition * weights.c;
                        return shadeBlinnPhong(unitNormal, worldPosition, *cameraPosition,
                                               pixelMaterial, light, ambientIntensity).toPixelColor();
                    }, &depthBuffer);
            } else {
                TriangleRasterizer::fillTriangle(canvas, a, b, c, color, &depthBuffer);
            }
        }
    }
}

void Renderer::clearDepth() {
    depthBuffer.clear();
}

float TriangleRasterizer::signedArea2(
        const ScreenVertex& a,
        const ScreenVertex& b,
        const ScreenVertex& c) {
    const float abX = b.x - a.x;
    const float abY = b.y - a.y;
    const float acX = c.x - a.x;
    const float acY = c.y - a.y;

    return abX * acY - abY * acX;
}

std::optional<TriangleRasterizer::Barycentric>
TriangleRasterizer::barycentric(const ScreenVertex &a,
    const ScreenVertex &b,
    const ScreenVertex &c,
    const ScreenVertex &p) {
    const float area = signedArea2(a, b, c);
    if (area == 0.0f) {
        return std::nullopt;
    }

    return Barycentric(
        signedArea2(b, c, p) / area,
        signedArea2(c, a, p) / area,
        signedArea2(a, b, p) / area );
}

bool TriangleRasterizer::containsPoint(
    const ScreenVertex &a,
    const ScreenVertex &b,
    const ScreenVertex &c,
    const ScreenVertex &p) {
    const std::optional<Barycentric> weights = barycentric(a, b, c, p);

    return weights &&
            weights->a >= 0.0f &&
            weights->b >= 0.0f &&
            weights->c >= 0.0f;
}

std::optional<TriangleRasterizer::BoundingBox>
TriangleRasterizer::boundingBox(const ScreenVertex &a,
        const ScreenVertex &b,
        const ScreenVertex &c,
        const Canvas &canvas) {
    const double left = std::min({a.x, b.x, c.x});
    const double top = std::min({a.y, b.y, c.y});
    const double right = std::max({a.x, b.x, c.x});
    const double bottom = std::max({a.y, b.y, c.y});

    const double minX = std::max(0.0, std::ceil(left));
    const double minY = std::max(0.0, std::ceil(top));
    const double maxX = std::min(canvas.getWidth() - 1.0,
        std::floor(right));
    const double maxY = std::min(canvas.getHeight() - 1.0,
        std::floor(bottom));

    if (minX > maxX || minY > maxY) {
        return std::nullopt;
    }

    return BoundingBox(
        static_cast<int>(minX),
        static_cast<int>(minY),
        static_cast<int>(maxX),
        static_cast<int>(maxY)
    );
}

bool passesEdgeTest(const ScreenVertex& start,
    const ScreenVertex& end,
    const ScreenVertex& sample) {
    const bool topLeft = end.y < start.y ||
        (end.y == start.y && end.x > start.x);

    const float edge = topLeft ? TriangleRasterizer::signedArea2(start, end, sample)
        : -TriangleRasterizer::signedArea2(end, start, sample);

    return edge > 0.0f || (edge == 0.0f && topLeft);
}

void TriangleRasterizer::fillTriangle(Canvas& canvas, const ScreenVertex& a, const ScreenVertex& b,
                                      const ScreenVertex& c, PixelColor color, DepthBuffer* depthBuffer) {
    fillTriangleImpl(canvas, a, b, c, color, nullptr, depthBuffer);
}

void TriangleRasterizer::fillTriangleInterpolated(Canvas& canvas, const ScreenVertex& a, const ScreenVertex& b,
                                                  const ScreenVertex& c, const std::array<Color, 3>& vertexColors,
                                                  DepthBuffer* depthBuffer) {
    fillTriangleShaded(canvas, a, b, c, [&vertexColors](const Barycentric& weights) {
        const Color color = vertexColors[0] * weights.a +
                            vertexColors[1] * weights.b +
                            vertexColors[2] * weights.c;
        return color.toPixelColor();
    }, depthBuffer);
}

void TriangleRasterizer::fillTriangleShaded(Canvas& canvas,
    const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c,
    const PixelShader& shader, DepthBuffer* depthBuffer) {
    fillTriangleImpl(canvas, a, b, c, PixelColor{}, &shader, depthBuffer);
}

void TriangleRasterizer::fillTriangleImpl(Canvas& canvas, const ScreenVertex& a, const ScreenVertex& b,
                                          const ScreenVertex& c, PixelColor color,
                                          const PixelShader* shader, DepthBuffer* depthBuffer) {
    const float area = signedArea2(a, b, c);
    if (area == 0.0f)
    {
        return;
    }

    const ScreenVertex& secondVertex = area > 0.0f ? b : c;
    const ScreenVertex& thirdVertex = area > 0.0f ? c : b;
    const std::optional<BoundingBox> bounds = boundingBox(a, b, c, canvas);
    if (!bounds)
    {
        return;
    }

    for (int y = bounds->minY; y <= bounds->maxY; ++y)
    {
        for (int x = bounds->minX; x <= bounds->maxX; ++x)
        {
            const ScreenVertex sample{static_cast<float>(x), static_cast<float>(y), 0.0f};

            if (!passesEdgeTest(a, secondVertex, sample) || !passesEdgeTest(secondVertex, thirdVertex, sample) ||
                !passesEdgeTest(thirdVertex, a, sample))
            {
                continue;
            }
            const PixelPoint point(x, y);
            PixelColor pixelColor = color;

            if (depthBuffer != nullptr || shader != nullptr)
            {
                const std::optional<Barycentric> weights = barycentric(a, b, c, sample);
                if (!weights)
                {
                    continue;
                }

                Barycentric attributeWeights = *weights;
                if (shader != nullptr) {
                    const float weightedA = weights->a * a.inverseW;
                    const float weightedB = weights->b * b.inverseW;
                    const float weightedC = weights->c * c.inverseW;
                    const float sum = weightedA + weightedB + weightedC;
                    if (!std::isfinite(sum) || sum <= 0.0f) {
                        continue;
                    }

                    attributeWeights = {weightedA / sum, weightedB / sum, weightedC / sum};
                }

                if (depthBuffer != nullptr)
                {
                    const float depth = weights->a * a.depth + weights->b * b.depth + weights->c * c.depth;
                    if (!depthBuffer->testAndSet(point, depth))
                    {
                        continue;
                    }
                }

                if (shader != nullptr) {
                    pixelColor = (*shader)(attributeWeights);
                }
            }
            canvas.setPixel(point, pixelColor);
        }
    }
}