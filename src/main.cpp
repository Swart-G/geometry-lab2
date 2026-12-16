#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

#include "geometry/PlyLoader.hpp"
#include "geometry/mesh.hpp"
#include "geometry/triangle.hpp"

#include "math/Mat4.hpp"

#include "render/Canvas.hpp"
#include "render/VulkanPresenter.hpp"
#include "render/Renderer.hpp"

namespace {
void importModel(Mesh& mesh, const std::string& path) {
    const std::filesystem::path modelPath = std::filesystem::path(GEOMETRY_LAB2_SOURCE_DIR) / path;
    const PlyModel model = PlyLoader::load(modelPath.string());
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
        Triangle triangle({
            Corner(indices[face[0]], 0),
            Corner(indices[face[1]], 0),
            Corner(indices[face[2]], 0)
        });
        triangle.colors = {model.vertices[face[0]].color,
                           model.vertices[face[1]].color,
                           model.vertices[face[2]].color};
        mesh.addTriangle(triangle);
    }

    if (mesh.getTriangleCount() == 0) {
        throw std::runtime_error("PLY model has no non-degenerate triangles");
    }

    mesh.generateSmoothNormals();
    std::cout << "Loaded " << path << " (" << model.vertices.size() << " PLY vertices, "
              << mesh.getTriangleCount() << " triangles)" << std::endl;
}
} // namespace





int main() {
    Mesh mesh;
    try {
        // importModel(mesh, "test_models/cube.ply");
        importModel(mesh, "test_models/torus.ply");
        // importModel(mesh, "test_models/function-graph.ply");
        // importModel(mesh, "test_models/surface-of-revolution.ply");
        // importModel(mesh, "test_models/Goat skull.ply");
    } catch (const std::exception& error) {
        std::cerr << "Model loading failed: " << error.what() << std::endl;
        return 1;
    }

    VulkanPresenter presenter(500, 500, "PLY model");
    const VkExtent2D extent = presenter.framebufferExtent();
    Canvas canvas(static_cast<int>(extent.width), static_cast<int>(extent.height));
    Renderer renderer(canvas);

    const Vec3 cameraPosition{3.0f, 3.0f, -5.0f};
    const Mat4 view = Mat4::lookAt(
        cameraPosition,
        Vec3(0, 0, 0),
        Vec3(0, 1, 0)
    );

    const Mat4 projection = Mat4::perspective(
        45.0f,
        static_cast<float>(canvas.getWidth()) / canvas.getHeight(),
        1.0f,
        10.0f
    );

    enum class RenderMode {
        WireFrame,
        SolidWithCulling,
        SolidTwoSided,
        SolidGouraud,
        SolidPhong
    };
    RenderMode mode = RenderMode::SolidPhong;

    float angleX, angleY, angleZ = 0.0f;
    bool firstFrame = true;

    while (true) {
        presenter.pollEvents();
        if (presenter.shouldClose()) {
            break;
        }

        const RenderMode previousMode = mode;
        if (presenter.isKeyDown(GLFW_KEY_1)) {
            mode = RenderMode::WireFrame;
        } else if (presenter.isKeyDown(GLFW_KEY_2)) {
            mode = RenderMode::SolidWithCulling;
        } else if (presenter.isKeyDown(GLFW_KEY_3)) {
            mode = RenderMode::SolidTwoSided;
        } else if (presenter.isKeyDown(GLFW_KEY_4)) {
            mode = RenderMode::SolidGouraud;
        } else if (presenter.isKeyDown(GLFW_KEY_5)) {
            mode = RenderMode::SolidPhong;
        }

        if (presenter.isKeyDown(GLFW_KEY_LEFT)) {
            angleY -= 5.0f;
        }
        if (presenter.isKeyDown(GLFW_KEY_RIGHT)) {
            angleY += 5.0f;
        }
        if (presenter.isKeyDown(GLFW_KEY_UP)) {
            angleX += 5.0f;
        }
        if (presenter.isKeyDown(GLFW_KEY_DOWN)) {
            angleX -= 5.0f;
        }

        const Mat4 model = Mat4::rotationXYZ(angleX, angleY, angleZ);
        if (mode == RenderMode::WireFrame) {
            renderer.drawWireFrame(mesh, model, view, projection);
        } else {
            renderer.clearDepth();
            const bool cullBackFace = mode != RenderMode::SolidTwoSided;
            Shading shading = Shading::Flat;
            if (mode == RenderMode::SolidGouraud) {
                shading = Shading::Gouraud;
            } else if (mode == RenderMode::SolidPhong) {
                shading = Shading::Phong;
            }
            renderer.drawSolid(mesh, model, view, projection, cullBackFace, shading, cameraPosition);
        }

        if (!presenter.present(canvas)) {
            return 1;
        }

        canvas.clear();

        firstFrame = false;
        angleX = std::fmod(angleX, 360.0f);
        angleY = std::fmod(angleY, 360.0f);
        angleZ = std::fmod(angleZ, 360.0f);
    }

}
