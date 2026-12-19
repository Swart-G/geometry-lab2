#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <cmath>
#include <exception>
#include <filesystem>
#include <iostream>
#include <algorithm>

#include "geometry/PlyLoader.hpp"
#include "geometry/mesh.hpp"
#include "geometry/MeshGenerators.hpp"

#include "math/Mat4.hpp"

#include "render/Canvas.hpp"
#include "render/VulkanPresenter.hpp"
#include "render/Renderer.hpp"

Vec3 getForwardVector(float angleX, float angleY) {
    constexpr float deg2rad = 3.14159265f / 180.0f;

    float radAngleX = deg2rad * angleX;
    float radAngleY = deg2rad * angleY;
    float cosX = std::cos(radAngleX);

    return Vec3(
        cosX * std::cos(radAngleY),
        std::sin(radAngleX),
        cosX * std::sin(radAngleY)
    );
}


int main() {
    Mesh mesh;
    std::filesystem::path modelPath;
    bool isChoicedRedyModel = false;
    int choice;
    std::cout << "Что выводить? Фигуры:\n" <<
        "1 -  Готовый куб\n" <<
        "2 - Сгенерировать Тор\n" <<
        "3 - Готовый Тор\n" <<
        "4 - Сгенерировать тело вращение\n" <<
        "5 - Готовое тело вращения\n" <<
        "6 - Сгенерировть график функции\n" <<
        "7 - Готовый график функции\n" <<
        "8 - Модель из файла (Goat skull.ply)\n" <<
        "Ввод: ";
    std::cin >> choice;

    switch (choice) {
    case 1: {
            isChoicedRedyModel = true;
            modelPath = std::filesystem::path(GEOMETRY_LAB2_SOURCE_DIR) / "test_models/cube.ply";
            break;
        }
    case 2: {
        mesh = mesh_generators::makeTorus(1.0f, 0.30f, 96, 24);
        break;
    }
    case 3: {
        isChoicedRedyModel = true;
        modelPath = std::filesystem::path(GEOMETRY_LAB2_SOURCE_DIR) / "test_models/torus.ply";
        break;
    }
    case 4: {
        const mesh_generators::ProfilePoint profile[] = {
            {0.00f, -1.10f},
            {0.48f, -1.07f},
            {0.58f, -0.90f},
            {0.72f, -0.55f},
            {0.75f, -0.20f},
            {0.60f,  0.20f},
            {0.38f,  0.55f},
            {0.36f,  0.80f},
            {0.48f,  1.05f}
        };

        mesh = mesh_generators::makeSurfaceOfRevolution(profile, 96);
        break;
    }
    case 5: {
        isChoicedRedyModel = true;
        modelPath = std::filesystem::path(GEOMETRY_LAB2_SOURCE_DIR) / "test_models/surface-of-revolution.ply";
        break;
    }
    case 6: {
        mesh = mesh_generators::makeFunctionGraph([](float x, float z) { return 0.3f * std::sin(x) * std::cos(z); },
                                                       -1.5f, 1.5f, // x
                                                       -1.5f, 1.5f, // z
                                                       64, 64);
        break;
    }
    case 7: {
        isChoicedRedyModel = true;
        modelPath = std::filesystem::path(GEOMETRY_LAB2_SOURCE_DIR) / "test_models/function-graph.ply";
        break;
    }
    case 8: {
        isChoicedRedyModel = true;
        modelPath = std::filesystem::path(GEOMETRY_LAB2_SOURCE_DIR) / "test_models/Goat skull.ply";
        break;
    }
    }


    if (isChoicedRedyModel) {
        try {
            mesh = PlyLoader::loadMesh(modelPath.string());

            std::cout << "Loaded " << modelPath.filename().string() << " ("
                      << mesh.getVertexCount() << " mesh vertices, "
                      << mesh.getTriangleCount() << " triangles)" << std::endl;
        } catch (const std::exception& error) {
            std::cerr << "Model loading failed: " << error.what() << std::endl;
            return 1;
        }

    }





    VulkanPresenter presenter(500, 500, "GEOMETRY2");
    const VkExtent2D extent = presenter.framebufferExtent();
    Canvas canvas(static_cast<int>(extent.width), static_cast<int>(extent.height));
    Renderer renderer(canvas);



    const Mat4 projection = Mat4::perspective(
        45.0f,
        static_cast<float>(canvas.getWidth()) / canvas.getHeight(),
        1.0f,
        30.0f
    );

    enum class RenderMode {
        WireFrame,
        SolidWithCulling,
        SolidTwoSided,
        SolidGouraud,
        SolidPhong
    };
    RenderMode mode = RenderMode::SolidPhong;

    float angleX = 0.0f, angleY = 0.0f, angleZ = 0.0f;
    Vec3 cameraPosition{-4.0f, 4.0f, -4.0f};
    float camAngleX = -35.0f, camAngleY = 45.0f;
    const Vec3 worldUp(0.0f, 1.0f, 0.0f );
    const float velocity = 0.1f;

    while (true) {
        presenter.pollEvents();
        if (presenter.shouldClose()) {
            break;
        }

        camAngleX = std::clamp(camAngleX, -85.0f, 85.0f);
        const Vec3 forward = getForwardVector(camAngleX, camAngleY);
        const Vec3 right = forward.cross(worldUp).normalized();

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

        if (presenter.isKeyDown(GLFW_KEY_Q)) angleY -= 1.0f;
        if (presenter.isKeyDown(GLFW_KEY_E)) angleY += 1.0f;


        if (presenter.isKeyDown(GLFW_KEY_UP)) camAngleX += 1.0f;
        if (presenter.isKeyDown(GLFW_KEY_DOWN)) camAngleX -= 1.0f;
        if (presenter.isKeyDown(GLFW_KEY_LEFT)) camAngleY -= 1.0f;
        if (presenter.isKeyDown(GLFW_KEY_RIGHT)) camAngleY += 1.0f;

        if (presenter.isKeyDown(GLFW_KEY_W)) cameraPosition = cameraPosition + forward * velocity;
        if (presenter.isKeyDown(GLFW_KEY_S)) cameraPosition = cameraPosition - forward * velocity;
        if (presenter.isKeyDown(GLFW_KEY_A)) cameraPosition = cameraPosition - right * velocity;
        if (presenter.isKeyDown(GLFW_KEY_D)) cameraPosition = cameraPosition + right * velocity;
        if (presenter.isKeyDown(GLFW_KEY_SPACE)) cameraPosition = cameraPosition + worldUp * velocity;
        if (presenter.isKeyDown(GLFW_KEY_LEFT_CONTROL)) cameraPosition = cameraPosition - worldUp * velocity;


        const Mat4 view = Mat4::lookAt(
            cameraPosition,
            cameraPosition + forward,
            worldUp
        );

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

        angleX = std::fmod(angleX, 360.0f);
        angleY = std::fmod(angleY, 360.0f);
        angleZ = std::fmod(angleZ, 360.0f);
        camAngleY = std::fmod(camAngleY, 360.0f);
    }

}
