#ifndef GEOMETRY_LAB2_TRIANGLE_HPP
#define GEOMETRY_LAB2_TRIANGLE_HPP

#include <array>
#include <cstdint>
#include <optional>

#include "render/Color.hpp"

struct Corner {
    std::uint32_t vertexIndex;
    std::uint32_t normalIndex;
};

struct Triangle {
    std::array<Corner, 3> corners;
    std::uint32_t faceNormalIndex = 0;
    std::optional<std::array<Color, 3>> colors;
};

#endif // GEOMETRY_LAB2_TRIANGLE_HPP
