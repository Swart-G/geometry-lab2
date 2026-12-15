#ifndef GEOMETRY_LAB2_MESH_HPP
#define GEOMETRY_LAB2_MESH_HPP

#include <unordered_map>
#include <vector>

#include "geometry/triangle.hpp"
#include "math/Vec3.hpp"

class Mesh {
public:
    Mesh();
    virtual ~Mesh() = default;

    enum class CornerNormals {
        FromFace,
        Provided
    };

    std::uint32_t addVertex(const Vec3& vertex);
    std::uint32_t addNormal(const Vec3& normal);
    std::uint32_t addTriangle(Triangle& triangle,
                              CornerNormals cornerNormals = CornerNormals::FromFace);
    
    void generateSmoothNormals();

    Vec3 getVertex(std::uint32_t vertexIndex) const;
    Vec3 getNormal(std::uint32_t normalIndex) const;
    Triangle getTriangle(std::uint32_t triangleIndex) const;

    std::size_t getVertexCount() const;
    std::size_t getNormalCount() const;
    std::size_t getTriangleCount() const;


private:
    Vec3 calculateFaceNormal(const Triangle& triangle) const;

    std::vector<Triangle> triangles;
    std::vector<Vec3> vertices;
    std::vector<Vec3> normals;

    std::unordered_map<Vec3, std::uint32_t, Vec3Hash> vertexIndices;
    std::unordered_map<Vec3, std::uint32_t, Vec3Hash> normalIndices;
};

#endif // GEOMETRY_LAB2_MESH_HPP
