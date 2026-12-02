#ifndef GEOMRTEY_LAB2_TRIANGLE_HPP
#define GEOMRTEY_LAB2_TRIANGLE_HPP

#include <array>
#include <cstdint>

struct Corner {
    std::uint32_t vertexIndex;
    std::uint32_t normalIndex;
};

struct Triangle {
    std::array<Corner, 3> corners;
};

#endif // GEOMRTEY_LAB2_TRIANGLE_HPP
