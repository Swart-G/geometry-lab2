#include <algorithm>
#include <cmath>

#include "render/TriangleRasterizer.hpp"
#include "render/Canvas.hpp"
#include "render/DepthBuffer.hpp"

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