#ifndef GEOMETRY_LAB2_DIRECTIONALLIGHT_HPP
#define GEOMETRY_LAB2_DIRECTIONALLIGHT_HPP

#include "math/Vec3.hpp"
#include "render/Color.hpp"

struct DirectionalLight {
    Vec3 directionToLight{0.0f, 0.0f, -1.0f};
    Color color{1.0f, 1.0f, 1.0f};
    float intensity = 1.0f;
};

#endif // GEOMETRY_LAB2_DIRECTIONALLIGHT_HPP
