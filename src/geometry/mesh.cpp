#include "geometry/mesh.hpp"

#include <cmath>
#include <stdexcept>
#include <optional>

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
    const float length = normal.length();
    if (!std::isfinite(length) || length == 0.0f) {
        throw std::invalid_argument("Normal must have a finite, non-zero length");
    }

    const Vec3 unitNormal = normal / length;
    const std::unordered_map<Vec3, std::uint32_t, Vec3Hash>::const_iterator existing =
        normalIndices.find(unitNormal);
    if (existing != normalIndices.cend()) {
        return existing->second;
    }

    const std::uint32_t index = static_cast<std::uint32_t>(normals.size());
    normals.push_back(unitNormal);
    try {
        normalIndices.emplace(unitNormal, index);
    } catch (...) {
        normals.pop_back();
        throw;
    }
    return index;
}

Vec3 Mesh::calculateFaceNormal(const Triangle& triangle) const {
    Vec3 a = vertices[triangle.corners[0].vertexIndex];
    Vec3 b = vertices[triangle.corners[1].vertexIndex];
    Vec3 c = vertices[triangle.corners[2].vertexIndex];
    return (b-a).cross(c-a);
}

std::uint32_t Mesh::addTriangle(Triangle& triangle, CornerNormals cornerNormals) {
    const bool keepCornerNormals = cornerNormals == CornerNormals::Provided;
    for (const Corner& corner : triangle.corners) {
        if (corner.vertexIndex >= vertices.size()) {
            throw std::out_of_range("Vertex index out of range");
        }
        if (keepCornerNormals && corner.normalIndex >= normals.size()) {
            throw std::out_of_range("Normal index out of range");
        }
    }

    const Vec3 faceNormal = calculateFaceNormal(triangle);
    if (faceNormal.length() == 0.0f) {
        throw std::invalid_argument("Degenerate triangle");
    }

    Triangle storedTriangle = triangle;
    storedTriangle.faceNormalIndex = addNormal(faceNormal);
    if (!keepCornerNormals) {
        for (Corner& corner : storedTriangle.corners) {
            corner.normalIndex = storedTriangle.faceNormalIndex;
        }
    }

    triangles.push_back(storedTriangle);
    triangle = storedTriangle;
    return static_cast<std::uint32_t>(triangles.size() - 1);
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

void Mesh::generateSmoothNormals() {
    std::vector<Vec3> normalSums(vertices.size(), Vec3{0.0f, 0.0f, 0.0f});

    for (const Triangle& triangle : triangles) {
        const Vec3 areaNormal = calculateFaceNormal(triangle);
        for (const Corner& corner : triangle.corners) {
            Vec3& sum = normalSums[corner.vertexIndex];
            sum = sum + areaNormal;
        }
    }

    std::vector<std::optional<std::uint32_t>> smoothIndices(vertices.size());
    for (std::size_t i = 0; i < normalSums.size(); ++i) {
        const float length = normalSums[i].length();
        if (std::isfinite(length) && length > 0.0f) {
            smoothIndices[i] = addNormal(normalSums[i]);
        }
    }

    for (Triangle& triangle : triangles) {
        for (Corner& corner : triangle.corners) {
            corner.normalIndex =
                smoothIndices[corner.vertexIndex].value_or(triangle.faceNormalIndex);
        }
    }
}