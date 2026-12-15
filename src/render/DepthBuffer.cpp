#include "render/DepthBuffer.hpp"
#include "render/Canvas.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>

DepthBuffer::DepthBuffer(const Canvas &canvas)
: width(canvas.getWidth()), height(canvas.getHeight()) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("DepthBuffer dimensions must be non-negative");
    }

    const std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    depths.resize(count, std::numeric_limits<float>::infinity());
}

void DepthBuffer::clear() {
    std::fill(depths.begin(), depths.end(), std::numeric_limits<float>::infinity());
}

bool DepthBuffer::testAndSet(PixelPoint point, float depth) {
    if (point.x < 0 || point.x >= width || point.y < 0 || point.y >= height || !std::isfinite(depth)) {
        return false;
    }

    const std::size_t index =
        static_cast<std::size_t>(point.y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(point.x);

    float& storedDepth = depths[index];
    if (depth < storedDepth) {
        storedDepth = depth;
        return true;
    }

    return false;
}
