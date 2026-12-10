#include "math/Mat4.hpp"

#include <array>
#include <cmath>
#include <numbers>

Vec4 Mat4::operator*(const Vec4& v) const {
    Vec4 result;
    result.x = a1*v.x + a2*v.y + a3*v.z + a4*v.w;
    result.y = b1*v.x + b2*v.y + b3*v.z + b4*v.w;
    result.z = c1*v.x + c2*v.y + c3*v.z + c4*v.w;
    result.w = d1*v.x + d2*v.y + d3*v.z + d4*v.w;
    return result;
}

Mat4 Mat4::operator*(const Mat4& secondM) const {
    std::array<std::array<float, 4>, 4> result;

    const float left[4][4]{
        {a1, a2, a3, a4},
        {b1, b2, b3, b4},
        {c1, c2, c3, c4},
        {d1, d2, d3, d4}
    };
    const float right[4][4]{
        {secondM.a1, secondM.a2, secondM.a3, secondM.a4},
        {secondM.b1, secondM.b2, secondM.b3, secondM.b4},
        {secondM.c1, secondM.c2, secondM.c3, secondM.c4},
        {secondM.d1, secondM.d2, secondM.d3, secondM.d4}
    };

    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            float sum = 0.0f;

            for (int i = 0; i < 4; i++) {
                sum += left[row][i] * right[i][col];
            }

            result[row][col] = sum;
        }
    }

    return Mat4{
        result[0][0], result[0][1], result[0][2], result[0][3],
        result[1][0], result[1][1], result[1][2], result[1][3],
        result[2][0], result[2][1], result[2][2], result[2][3],
        result[3][0], result[3][1], result[3][2], result[3][3]
    };
}

Mat4 Mat4::unit() {
    return Mat4{
        .a1 = 1.0f,
        .b2 = 1.0f,
        .c3 = 1.0f,
        .d4 = 1.0f
    };
}

Mat4 Mat4::rotationXYZ(float xDegrees, float yDegrees, float zDegrees) {
    constexpr float degreesToRadians = std::numbers::pi_v<float> / 180.0f;

    const float x = xDegrees * degreesToRadians;
    const float y = yDegrees * degreesToRadians;
    const float z = zDegrees * degreesToRadians;

    const Mat4 rx{
        .a1 = 1.0f,
        .b2 = std::cos(x), .b3 = -std::sin(x),
        .c2 = std::sin(x), .c3 =  std::cos(x),
        .d4 = 1.0f
    };

    const Mat4 ry{
        .a1 =  std::cos(y), .a3 = std::sin(y),
        .b2 = 1.0f,
        .c1 = -std::sin(y), .c3 = std::cos(y),
        .d4 = 1.0f
    };

    const Mat4 rz{
        .a1 = std::cos(z), .a2 = -std::sin(z),
        .b1 = std::sin(z), .b2 =  std::cos(z),
        .c3 = 1.0f,
        .d4 = 1.0f
    };

    return rz * ry * rx;
}

Mat4 Mat4::lookAt(const Vec3& camera, const Vec3& object, const Vec3& up) {
    const Vec3 forward = (object - camera).normalized();
    const Vec3 right = forward.cross(up).normalized();
    const Vec3 cameraUp = right.cross(forward).normalized();
    const Vec3 back = forward * -1.0f;

    return Mat4{
        right.x, right.y, right.z, -right.dot(camera),
        cameraUp.x, cameraUp.y, cameraUp.z, -cameraUp.dot(camera),
        back.x, back.y, back.z, -back.dot(camera),
        0.0f, 0.0f, 0.0f, 1.0f
    };
}

Mat4 Mat4::perspective(float fovYDegrees, float aspectRatio, float nearPlane, float farPlane) {
    const float halfFovRadians =
    fovYDegrees * std::numbers::pi_v<float> / 360.0f;

    const float f = 1.0f / std::tan(halfFovRadians);

    return Mat4{
        .a1 = f / aspectRatio,
        .b2 = f,
        .c3 = farPlane / (nearPlane - farPlane),
        .c4 = farPlane * nearPlane / (nearPlane - farPlane),
        .d3 = -1.0f
    };
}
