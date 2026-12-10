#include <cmath>
#include <iostream>
#include <thread>

#include "geometry/mesh.hpp"
#include "math/Mat4.hpp"
#include "render/Canvas.hpp"
#include "render/VulkanPresenter.hpp"

int main() {

    VulkanPresenter presenter(500, 500, "Тест");
    const VkExtent2D extent = presenter.framebufferExtent();

    Mesh mesh;
    std::vector<uint32_t> vertexIndices;

    Canvas canvas(
        static_cast<int>(extent.width),
        static_cast<int>(extent.height)
    );

    const std::array<Vec3, 8> points{{
        {-1, -1,  1},
        { 1, -1,  1},
        { 1,  1,  1},
        {-1,  2,  1},
        {-1, -1, -1},
        { 1, -1, -1},
        { 1,  1, -1},
        {-1,  1, -1},
    }};
    for (Vec3 i : points) {
        vertexIndices.push_back(mesh.addVertex(i));
    }

    const std::array<std::array<std::size_t, 4>, 6> faces{{
    {0, 1, 2, 3}, // Z+
    {4, 7, 6, 5}, // Z-
    {0, 3, 7, 4}, // X-
    {1, 5, 6, 2}, // X+
    {3, 2, 6, 7}, // Y+
    {0, 4, 5, 1}, // Y-
    }};

    const std::array<Edge, 12> edges{{
        {0, 1}, {1, 2}, {2, 3}, {3, 0},
        {4, 5}, {5, 6}, {6, 7}, {7, 4},
        {0, 4}, {1, 5}, {2, 6}, {3, 7},
    }};

    for (std::array<std::size_t, 4> face : faces) {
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

    std::cout << "Количество точек: " << mesh.getVertexCount() << std::endl;
    std::cout << "Количество треугольников: " << mesh.getTriangleCount() <<  std::endl;
    std::cout << "Количество нормалей: " << mesh.getNormalCount() << std::endl;




    const Mat4 view = Mat4::lookAt(
        Vec3(3, 3, -5),
        Vec3(0, 0, 0),
        Vec3(0, 1, 0)
    );

    const Mat4 projection = Mat4::perspective(
        45.0f,
        static_cast<float>(canvas.getWidth()) / canvas.getHeight(),
        1.0f,
        10.0f
    );


    float angle = 0.0f;
    while (true) {
        presenter.pollEvents();
        if (presenter.shouldClose()) {
            break;
        }


        const Mat4 model = Mat4::rotationXYZ(angle, angle, angle);

        const Mat4 mvp = projection * view * model;

        std::array<PixelPoint, 8> screenPoints{};

        for (std::size_t i = 0; i < points.size(); ++i)
        {
            screenPoints[i] = canvas.pointToScreen(points[i], mvp);
        }
        for (const Edge& edge : edges)
        {
            canvas.drawLine(screenPoints[edge.start], screenPoints[edge.end]);
        }

        if (!presenter.present(canvas)) {
            return 1;
        }

        canvas.clear();

        angle += 0.5f;
        if (angle >= 360.0f) {
            angle -= 360.0f;
        }
    }

}