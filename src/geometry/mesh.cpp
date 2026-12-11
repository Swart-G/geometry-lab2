#include "geometry/mesh.hpp"

#include <stdexcept>

Mesh::Mesh() = default;

std::uint32_t Mesh::addVertex(const Vec3& vertex) {
    const auto it = vertexIndices.find(vertex);
    if (it == vertexIndices.end()) {
        vertices.push_back(vertex);
        vertexIndices[vertex] = vertices.size() - 1; // index
        return vertices.size() - 1;
    }
    return it->second;
}

std::uint32_t Mesh::addNormal(const Vec3& normal) {
    const auto it = normalIndices.find(normal);
    if (it == normalIndices.end()) {
        normals.push_back(normal);
        normalIndices[normal] = normals.size() - 1;
        return normals.size() - 1;
    }
    return it->second;
}

Vec3 Mesh::calculateFaceNormal(const Triangle& triangle) const {
    Vec3 a = vertices[triangle.corners[0].vertexIndex];
    Vec3 b = vertices[triangle.corners[1].vertexIndex];
    Vec3 c = vertices[triangle.corners[2].vertexIndex];
    return (b-a).cross(c-a);
}

std::uint32_t Mesh::addTriangle(Triangle& triangle) {
    for (Corner& corner : triangle.corners) {
        if (corner.vertexIndex >= vertices.size()) {
            throw std::out_of_range("Vertex index out of range");
        }
    }

    Vec3 normal = calculateFaceNormal(triangle);
    if (normal.length() == 0) {
        throw std::invalid_argument("Degenerate triangle");
    }
    normal = normal.normalized();

    const uint32_t normaIndex = addNormal(normal);
    for (Corner& corner : triangle.corners) {
        corner.normalIndex = normaIndex;
    }

    triangles.push_back(triangle);
    return triangles.size() - 1;
}

Vec3 Mesh::getVertex(const std::uint32_t vertexIndex) const {
    return vertices.at(vertexIndex);
}

Vec3 Mesh::getNormal(const std::uint32_t normalIndex) const {
    return normals.at(normalIndex);
}

Triangle Mesh::getTriangle(const std::uint32_t triangleIndex) const {
    return triangles.at(triangleIndex);
}

std::size_t Mesh::getVertexCount() const {
    return vertices.size();
}

std::size_t Mesh::getNormalCount() const {
    return normals.size();
}

std::size_t Mesh::getTriangleCount() const {
    return triangles.size();
}
