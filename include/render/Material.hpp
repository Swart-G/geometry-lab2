#ifndef GEOMETRY_LAB2_MATERIAL_HPP
#define GEOMETRY_LAB2_MATERIAL_HPP

#include "render/Color.hpp"

struct Material {
    Color baseColor{1.0f, 1.0f, 1.0f};
    float shininess = 32.0f;
    float specularStrength = 0.3f;
};

#endif // GEOMETRY_LAB2_MATERIAL_HPP
