#ifndef GEOMETRY_LAB2_CLIPVERTEX_HPP
#define GEOMETRY_LAB2_CLIPVERTEX_HPP

#include "Color.hpp"
#include "math/Vec4.hpp"
#include "math/Vec3.hpp"

struct ClipVertex {
    Vec4 position;
    Color color{};
    Vec3 normal{};
    Vec3 worldPosition{};
};

#endif //GEOMETRY_LAB2_CLIPVERTEX_HPP
