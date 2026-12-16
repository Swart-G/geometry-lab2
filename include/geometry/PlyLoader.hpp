#ifndef GEOMETRY_LAB2_PLYLOADER_HPP
#define GEOMETRY_LAB2_PLYLOADER_HPP

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "geometry/mesh.hpp"
#include "math/Vec3.hpp"
#include "render/Color.hpp"

struct PlyVertex {
    Vec3 position;
    Color color;
};

struct PlyModel {
    std::vector<PlyVertex> vertices;
    std::vector<std::array<std::uint32_t, 3>> triangles;
};

class PlyLoader {
public:
    static PlyModel load(const std::string& path);
    static Mesh loadMesh(const std::string& path);
};

#endif // GEOMETRY_LAB2_PLYLOADER_HPP
