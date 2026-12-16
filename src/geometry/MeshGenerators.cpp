#include "geometry/MeshGenerators.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace mesh_generators {
    namespace {
        float angleAt(std::size_t index, std::size_t segmentCount) {
            return 2.0f * std::numbers::pi_v<float> *
                   (static_cast<float>(index) / static_cast<float>(segmentCount));
        }

        std::size_t sampleCount(std::size_t rows, std::size_t columns) {
            std::size_t maxSamples = std::numeric_limits<std::uint32_t>::max() / 3;
            if (rows == 0 || columns == 0 || rows > maxSamples / columns) {
                throw std::invalid_argument("Mesh resolution is too large");
            }
            return rows * columns;
        }

        void addTriangle(Mesh& mesh, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
            Triangle triangle{};
            triangle.corners = {Corner{a, 0}, Corner{b, 0}, Corner{c, 0}};
            mesh.addTriangle(triangle);
        }
    }


    Mesh makeTorus(float majorRadius, float minorRadius,
               std::size_t majorSegments, std::size_t minorSegments) {
        if (!std::isfinite(majorRadius + minorRadius) ||
            minorRadius <= 0.0f || majorRadius <= minorRadius) {
            throw std::invalid_argument("Torus requires majorRadius > minorRadius > 0");
            }
        if (majorSegments < 3 || minorSegments < 3) {
            throw std::invalid_argument("Torus requires at least three segments in each direction");
        }

        Mesh mesh;
        std::vector<std::uint32_t> indices(sampleCount(majorSegments, minorSegments));

        for (std::size_t i = 0; i < majorSegments; ++i) {
            const float u = angleAt(i, majorSegments);
            const float cosU = std::cos(u);
            const float sinU = std::sin(u);
            for (std::size_t j = 0; j < minorSegments; ++j) {
                const float v = angleAt(j, minorSegments);
                const float distance = majorRadius + minorRadius * std::cos(v);
                indices[i * minorSegments + j] = mesh.addVertex({
                    distance * cosU,
                    minorRadius * std::sin(v),
                    distance * sinU
                });
            }
        }

        for (std::size_t i = 0; i < majorSegments; ++i) {
            const std::size_t row = i * minorSegments;
            const std::size_t nextRow = ((i + 1) % majorSegments) * minorSegments;
            for (std::size_t j = 0; j < minorSegments; ++j) {
                const std::size_t next = (j + 1) % minorSegments;
                const std::uint32_t a = indices[row + j];
                const std::uint32_t b = indices[nextRow + j];
                const std::uint32_t c = indices[nextRow + next];
                const std::uint32_t d = indices[row + next];
                addTriangle(mesh, a, d, b);
                addTriangle(mesh, b, d, c);
            }
        }

        mesh.generateSmoothNormals();
        return mesh;
    }


    Mesh makeFunctionGraph(const std::function<float(float, float)>& function, float minX, float maxX, float minZ,
                           float maxZ, std::size_t xSegments, std::size_t zSegments) {
        if (!function) {
            throw std::invalid_argument("Function graph requires a height function");
        }
        if (!std::isfinite(minX) || !std::isfinite(maxX) || !std::isfinite(minZ) || !std::isfinite(maxZ) ||
            minX >= maxX || minZ >= maxZ) {
            throw std::invalid_argument("Function graph requires finite, increasing bounds");
        }
        if (xSegments == 0 || zSegments == 0) {
            throw std::invalid_argument("Function graph requires at least one segment on each axis");
        }

        const std::size_t columns = zSegments + 1;
        Mesh mesh;
        std::vector<std::uint32_t> indices(sampleCount(xSegments + 1, columns));

        for (std::size_t i = 0; i <= xSegments; ++i) {
            const float xFraction = static_cast<float>(i) / static_cast<float>(xSegments);
            const float x = std::lerp(minX, maxX, xFraction);
            for (std::size_t j = 0; j <= zSegments; ++j) {
                const float zFraction = static_cast<float>(j) / static_cast<float>(zSegments);
                const float z = std::lerp(minZ, maxZ, zFraction);
                const float y = function(x, z);
                if (!std::isfinite(y)) {
                    throw std::invalid_argument("Height function returned a non-finite value");
                }
                indices[i * columns + j] = mesh.addVertex({x, y, z});
            }
        }

        for (std::size_t i = 0; i < xSegments; ++i) {
            const std::size_t row = i * columns;
            const std::size_t nextRow = row + columns;
            for (std::size_t j = 0; j < zSegments; ++j) {
                const std::uint32_t a = indices[row + j];
                const std::uint32_t b = indices[nextRow + j];
                const std::uint32_t c = indices[nextRow + j + 1];
                const std::uint32_t d = indices[row + j + 1];
                addTriangle(mesh, a, d, b);
                addTriangle(mesh, b, d, c);
            }
        }

        mesh.generateSmoothNormals();
        return mesh;
    }

    Mesh makeSurfaceOfRevolution(std::span<const ProfilePoint> profile, std::size_t angularSegments) {
        if (profile.size() < 2 || angularSegments < 3) {
            throw std::invalid_argument("Surface of revolution requires two profile points and three angular segments");
        }

        for (std::size_t i = 0; i < profile.size(); ++i) {
            const ProfilePoint& point = profile[i];
            if (!std::isfinite(point.radius) || !std::isfinite(point.height) || point.radius < 0.0f) {
                throw std::invalid_argument("Profile requires finite coordinates and non-negative radii");
            }
            if (i > 0 && point.height <= profile[i - 1].height) {
                throw std::invalid_argument("Profile heights must be strictly increasing");
            }
            if (point.radius == 0.0f && i > 0 && i < profile.size() - 1) {
                throw std::invalid_argument("Only profile endpoints can lie on the rotation axis");
            }
        }
        if (profile.size() == 2 && profile.front().radius == 0.0f && profile.back().radius == 0.0f) {
            throw std::invalid_argument("Profile must have at least one positive radius");
        }

        Mesh mesh;
        std::vector<std::uint32_t> indices(sampleCount(profile.size(), angularSegments));

        for (std::size_t i = 0; i < profile.size(); ++i) {
            const ProfilePoint& point = profile[i];
            const std::size_t row = i * angularSegments;
            if (point.radius == 0.0f) {
                const std::uint32_t pole = mesh.addVertex({0.0f, point.height, 0.0f});
                std::fill_n(indices.data() + row, angularSegments, pole);
                continue;
            }
            for (std::size_t j = 0; j < angularSegments; ++j) {
                const float angle = angleAt(j, angularSegments);
                indices[row + j] =
                    mesh.addVertex({point.radius * std::cos(angle), point.height, point.radius * std::sin(angle)});
            }
        }

        for (std::size_t i = 0; i < profile.size() - 1; ++i) {
            const std::size_t lower = i * angularSegments;
            const std::size_t upper = lower + angularSegments;
            const bool lowerIsPole = profile[i].radius == 0.0f;
            const bool upperIsPole = profile[i + 1].radius == 0.0f;
            for (std::size_t j = 0; j < angularSegments; ++j) {
                const std::size_t next = (j + 1) % angularSegments;
                const std::uint32_t a = indices[lower + j];
                const std::uint32_t b = indices[lower + next];
                const std::uint32_t c = indices[upper + next];
                const std::uint32_t d = indices[upper + j];

                if (!lowerIsPole) {
                    addTriangle(mesh, a, d, b);
                }
                if (!upperIsPole) {
                    addTriangle(mesh, b, d, c);
                }
            }
        }

        mesh.generateSmoothNormals();
        return mesh;
    }

}
