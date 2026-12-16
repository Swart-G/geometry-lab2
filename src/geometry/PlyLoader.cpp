#include "geometry/PlyLoader.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace {
    struct Header {
        std::size_t vertexCount = 0;
        std::size_t faceCount = 0;
        std::vector<std::string> properties;
        std::vector<std::string> propertyTypes;
        bool binary = false;
        std::string countType;
        std::string indexType;
    };

    Header readHeader(std::istream& input) {
        std::string line;
        std::string token;
        if (!std::getline(input, line) || !(std::istringstream(line) >> token) || token != "ply") {
            throw std::runtime_error("Missing PLY signature");
        }

        Header header;
        std::string element;
        bool supportedFormat = false;
        bool faceIndices = false;

        while (std::getline(input, line)) {
            std::istringstream row(line);
            if (!(row >> token) || token == "comment" || token == "obj_info") {
                continue;
            }

            if (token == "format") {
                std::string encoding, version;
                if (!(row >> encoding >> version) || version != "1.0" ||
                    (encoding != "ascii" && encoding != "binary_little_endian")) {
                    throw std::runtime_error("Expected ASCII or little-endian binary PLY 1.0");
                }
                supportedFormat = true;
                header.binary = encoding == "binary_little_endian";
            } else if (token == "element") {
                std::int64_t count = 0;
                if (!(row >> element >> count) || count <= 0 ||
                    count > std::numeric_limits<std::uint32_t>::max()) {
                    throw std::runtime_error("Invalid PLY element count");
                }

                if (element == "vertex" && header.vertexCount == 0 && header.faceCount == 0) {
                    header.vertexCount = static_cast<std::size_t>(count);
                } else if (element == "face" && header.vertexCount != 0 && header.faceCount == 0) {
                    header.faceCount = static_cast<std::size_t>(count);
                } else {
                    throw std::runtime_error("Expected vertex followed by face");
                }
            } else if (token == "property") {
                std::string type, name;
                if (!(row >> type >> name)) {
                    throw std::runtime_error("Invalid PLY property");
                }

                if (element == "vertex" && type != "list") {
                    header.properties.push_back(name);
                    header.propertyTypes.push_back(type);
                } else if (element == "face" && type == "list" && !faceIndices) {
                    std::string indexType, listName;
                    if (!(row >> indexType >> listName) ||
                        (listName != "vertex_indices" && listName != "vertex_index")) {
                        throw std::runtime_error("Expected a list of face indices");
                    }
                    header.countType = name;
                    header.indexType = indexType;
                    faceIndices = true;
                } else {
                    throw std::runtime_error("Unsupported PLY property");
                }
            } else if (token == "end_header" && supportedFormat && header.faceCount != 0 && faceIndices) {
                return header;
            } else {
                throw std::runtime_error("Invalid PLY header");
            }
        }

        throw std::runtime_error("Missing end_header");
    }

    std::size_t findProperty(const Header& header, const std::string& name) {
        const std::vector<std::string>::const_iterator property =
            std::find(header.properties.cbegin(), header.properties.cend(), name);
        if (property == header.properties.cend()) {
            throw std::runtime_error("Missing vertex property: " + name);
        }
        return static_cast<std::size_t>(property - header.properties.cbegin());
    }

    std::uint32_t readLittleEndian(std::istream& input, std::size_t bytes) {
        std::array<unsigned char, 4> buffer{};
        if (!input.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(bytes))) {
            throw std::runtime_error("Unexpected end of binary PLY");
        }

        return static_cast<std::uint32_t>(buffer[0]) |
               (static_cast<std::uint32_t>(buffer[1]) << 8) |
               (static_cast<std::uint32_t>(buffer[2]) << 16) |
               (static_cast<std::uint32_t>(buffer[3]) << 24);
    }

    std::size_t binaryPropertySize(const std::string& type) {
        if (type == "float" || type == "float32") {
            return 4;
        }
        if (type == "uchar" || type == "uint8") {
            return 1;
        }
        throw std::runtime_error("Unsupported binary PLY vertex property: " + type);
    }

    float readColor(float channel) {
        if (channel < 0.0f || channel > 255.0f || std::floor(channel) != channel) {
            throw std::runtime_error("Expected an integer RGB channel in [0, 255]");
        }
        return channel / 255.0f;
    }
}

PlyModel PlyLoader::load(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open PLY: " + path);
    }

    const Header header = readHeader(input);
    const std::size_t x = findProperty(header, "x");
    const std::size_t y = findProperty(header, "y");
    const std::size_t z = findProperty(header, "z");
    const std::size_t red = findProperty(header, "red");
    const std::size_t green = findProperty(header, "green");
    const std::size_t blue = findProperty(header, "blue");

    std::vector<std::size_t> propertySizes;
    if (header.binary) {
        if ((header.countType != "uchar" && header.countType != "uint8") ||
            (header.indexType != "int" && header.indexType != "int32" &&
             header.indexType != "uint" && header.indexType != "uint32")) {
            throw std::runtime_error("Unsupported binary PLY face index types");
        }
        for (const std::string& type : header.propertyTypes) {
            propertySizes.push_back(binaryPropertySize(type));
        }
    }

    PlyModel model;
    std::string line;
    std::vector<float> fields(header.properties.size());
    for (std::size_t i = 0; i < header.vertexCount; ++i) {
        if (header.binary) {
            for (std::size_t j = 0; j < fields.size(); ++j) {
                const std::uint32_t raw = readLittleEndian(input, propertySizes[j]);
                fields[j] = propertySizes[j] == 4 ? std::bit_cast<float>(raw) : static_cast<float>(raw);
                if (!std::isfinite(fields[j])) {
                    throw std::runtime_error("Invalid PLY vertex");
                }
            }
        } else {
            if (!std::getline(input, line)) {
                throw std::runtime_error("Missing PLY vertex");
            }
            std::istringstream row(line);
            for (float& field : fields) {
                if (!(row >> field) || !std::isfinite(field)) {
                    throw std::runtime_error("Invalid PLY vertex");
                }
            }
        }
        model.vertices.push_back({
            {fields[x], fields[y], fields[z]},
            {readColor(fields[red]), readColor(fields[green]), readColor(fields[blue])}
        });
    }

    for (std::size_t i = 0; i < header.faceCount; ++i) {
        std::array<std::uint32_t, 3> face{};
        if (header.binary) {
            if (readLittleEndian(input, 1) != 3) {
                throw std::runtime_error("Expected a triangular PLY face");
            }
            for (std::uint32_t& index : face) {
                index = readLittleEndian(input, 4);
                if (index >= model.vertices.size()) {
                    throw std::runtime_error("PLY face index out of range");
                }
            }
        } else {
            if (!std::getline(input, line)) {
                throw std::runtime_error("Missing PLY face");
            }
            std::istringstream row(line);
            int size = 0;
            if (!(row >> size) || size != 3) {
                throw std::runtime_error("Expected a triangular PLY face");
            }
            for (std::uint32_t& index : face) {
                std::int64_t parsed = -1;
                if (!(row >> parsed) || parsed < 0 ||
                    static_cast<std::uint64_t>(parsed) >= model.vertices.size()) {
                    throw std::runtime_error("PLY face index out of range");
                }
                index = static_cast<std::uint32_t>(parsed);
            }
        }
        model.triangles.push_back(face);
    }

    return model;
}

Mesh PlyLoader::loadMesh(const std::string& path) {
    const PlyModel model = load(path);
    Mesh mesh;
    Vec3 lower = model.vertices.front().position;
    Vec3 upper = lower;
    for (const PlyVertex& vertex : model.vertices) {
        lower.x = std::min(lower.x, vertex.position.x);
        lower.y = std::min(lower.y, vertex.position.y);
        lower.z = std::min(lower.z, vertex.position.z);
        upper.x = std::max(upper.x, vertex.position.x);
        upper.y = std::max(upper.y, vertex.position.y);
        upper.z = std::max(upper.z, vertex.position.z);
    }

    const double width = static_cast<double>(upper.x) - lower.x;
    const double height = static_cast<double>(upper.y) - lower.y;
    const double depth = static_cast<double>(upper.z) - lower.z;
    const double extent = std::max({width, height, depth});
    if (extent <= 0.0) {
        throw std::runtime_error("PLY model has zero size");
    }

    const std::array<double, 3> center{
        lower.x + width * 0.5, lower.y + height * 0.5, lower.z + depth * 0.5
    };
    const double scale = 2.0 / extent;
    std::vector<std::uint32_t> indices;
    indices.reserve(model.vertices.size());
    for (const PlyVertex& vertex : model.vertices) {
        indices.push_back(mesh.addVertex({
            static_cast<float>((vertex.position.x - center[0]) * scale),
            static_cast<float>((vertex.position.y - center[1]) * scale),
            static_cast<float>((vertex.position.z - center[2]) * scale)
        }));
    }

    for (const std::array<std::uint32_t, 3>& face : model.triangles) {
        const Vec3 a = mesh.getVertex(indices[face[0]]);
        const Vec3 b = mesh.getVertex(indices[face[1]]);
        const Vec3 c = mesh.getVertex(indices[face[2]]);
        if ((b - a).cross(c - a).length() == 0.0f) {
            continue;
        }
        Triangle triangle{};
        triangle.corners = {
            Corner{indices[face[0]], 0},
            Corner{indices[face[1]], 0},
            Corner{indices[face[2]], 0}
        };
        triangle.colors = {model.vertices[face[0]].color,
                           model.vertices[face[1]].color,
                           model.vertices[face[2]].color};
        mesh.addTriangle(triangle);
    }

    if (mesh.getTriangleCount() == 0) {
        throw std::runtime_error("PLY model has no non-degenerate triangles");
    }

    mesh.generateSmoothNormals();
    return mesh;
}
