#ifndef GEOMRTEY_LAB2_VEC3_H
#define GEOMRTEY_LAB2_VEC3_H
#include <cstddef>

struct Vec3 {
    float x;
    float y;
    float z;

    Vec3 operator+(const Vec3 &secondV) const;
    Vec3 operator-(const Vec3 &secondV) const;
    Vec3 operator*(const float scalar) const;
    Vec3 operator/(const float scalar) const;
    bool operator==(const Vec3 &secondV) const;

    float dot(const Vec3& secondV) const;
    Vec3 cross(const Vec3 &second) const;
    float lengthSquared() const;
    float length() const;
    Vec3 normalized() const;

};

struct Vec3Hash {
    std::size_t operator()(const Vec3 &vertex) const;
};

#endif // GEOMRTEY_LAB2_VEC3_H
