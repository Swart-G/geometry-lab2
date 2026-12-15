#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <cmath>

#include "geometry/mesh.hpp"
#include "geometry/triangle.hpp"

#include "math/Mat4.hpp"

#include "render/Canvas.hpp"
#include "render/VulkanPresenter.hpp"
#include "render/Renderer.hpp"

int main() {
    VulkanPresenter presenter(500, 500, "Тест");
    const VkExtent2D extent = presenter.framebufferExtent();

    Mesh mesh;
    Canvas canvas(
        static_cast<int>(extent.width),
        static_cast<int>(extent.height)
    );
    Renderer renderer(canvas);

    const std::array<Vec3, 8> points{{
        {-1, -1,  1},
        { 1, -1,  1},
        { 1,  1,  1},
        {-1,  1,  1},
        {-1, -1, -1},
        { 1, -1, -1},
        { 1,  1, -1},
        {-1,  1, -1},
    }};
    std::vector<uint32_t> vertexIndices;
    for (Vec3 i : points) {
        vertexIndices.push_back(mesh.addVertex(i));
    }

    const std::array<std::array<std::size_t, 4>, 5> faces{{
    {0, 1, 2, 3}, // Z+
    {4, 7, 6, 5}, // Z-
    {0, 3, 7, 4}, // X-
    {1, 5, 6, 2}, // X+
    // {3, 2, 6, 7}, // Y+
    {0, 4, 5, 1}, // Y-
    }};


    for (const auto& face: faces) {
        Triangle t0({
            Corner(face[0], 0),
            Corner(face[1], 0),
            Corner(face[2], 0),
        });
        Triangle t1({
            Corner(face[0], 1),
            Corner(face[2], 2),
            Corner(face[3], 2),
        });


        mesh.addTriangle(t0);
        mesh.addTriangle(t1);
    }

    mesh.generateSmoothNormals();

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
    RenderMode mode = RenderMode::SolidWithCulling;

    float angle = 0.0f;
    while (true) {
        presenter.pollEvents();
        if (presenter.shouldClose()) {
            break;
        }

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

        const Mat4 model = Mat4::rotationXYZ(0.0f, angle, 0.0f);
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

        angle += 1.0f;
        if (angle >= 360.0f) {
            angle -= 360.0f;
        }
    }

}