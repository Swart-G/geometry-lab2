#ifndef GEOMETRY_LAB2_MAT4_HPP
#define GEOMETRY_LAB2_MAT4_HPP

#include "math/Vec4.hpp"
#include "math/Vec3.hpp"

struct Mat4 {
    float a1, a2, a3, a4;
    float b1, b2, b3, b4;
    float c1, c2, c3, c4;
    float d1, d2, d3, d4;

    Vec4 operator*(const Vec4& v) const;
    Mat4 operator*(const Mat4& secondM) const;

    static Mat4 unit();
    static Mat4 rotationXYZ(float xDegrees, float yDegrees, float zDegrees);
    static Mat4 lookAt(const Vec3& camera, const Vec3& object, const Vec3& up);
    static Mat4 perspective(float fovYDegrees, float aspectRatio, float nearPlane, float farPlane);
};

#endif // GEOMETRY_LAB2_MAT4_HPP
