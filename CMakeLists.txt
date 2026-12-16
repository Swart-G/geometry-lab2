cmake_minimum_required(VERSION 4.4)


project(geometry_lab2 LANGUAGES CXX)

add_executable(geometry_lab2
        src/math/Vec3.cpp
        src/math/Mat4.cpp

        src/geometry/mesh.cpp
        src/geometry/PlyLoader.cpp

        src/render/Canvas.cpp
        src/render/VulkanPresenter.cpp
        src/render/Renderer.cpp
        src/render/TriangleRasterizer.cpp
        src/render/DepthBuffer.cpp

        src/main.cpp
)

target_compile_features(geometry_lab2 PRIVATE cxx_std_20)
target_compile_definitions(geometry_lab2 PRIVATE
        "GEOMETRY_LAB2_SOURCE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}\""
)

find_package(glfw3 REQUIRED)
find_package(Vulkan REQUIRED)
target_link_libraries(geometry_lab2 PRIVATE
        glfw
        Vulkan::Vulkan
)

target_include_directories(geometry_lab2 PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
