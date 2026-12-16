#ifndef GEOMETRY_LAB2_MESHGENERATORS_HPP
#define GEOMETRY_LAB2_MESHGENERATORS_HPP

#include "geometry/mesh.hpp"

#include <cstddef>
#include <functional>
#include <span>

namespace mesh_generators {
    struct ProfilePoint {
        float radius;
        float height;
    };

    Mesh makeTorus(
        float majorRadius = 1.0f, float minorRadius = 0.34f,
        std::size_t majorSegments = 128, std::size_t minorSegments = 20
    );

    Mesh makeFunctionGraph(
        const std::function<float(float, float)>& function,
        float minX, float maxX, float minZ, float maxZ,
        std::size_t xSegments = 64, std::size_t zSegments = 64
    );

    Mesh makeSurfaceOfRevolution(
        std::span<const ProfilePoint> profile,
        std::size_t angularSegments = 72
    );
}

#endif // GEOMETRY_LAB2_MESHGENERATORS_HPP
