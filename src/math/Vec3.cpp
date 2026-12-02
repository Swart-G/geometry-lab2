#include "math/Vec3.hpp"

#include <math.h>
#include <stdexcept>

Vec3 Vec3::operator+(const Vec3 &secondV) const {
    return Vec3(
        x + secondV.x,
        y + secondV.y,
        z + secondV.z);
}

Vec3 Vec3::operator-(const Vec3 &secondV) const {
    return Vec3(
      x - secondV.x,
      y - secondV.y,
      z - secondV.z
    );
}

Vec3 Vec3::operator*(const float scalar) const {
    return Vec3(
        x * scalar,
        y * scalar,
        z * scalar);
}

Vec3 Vec3::operator/(const float scalar) const {
    if (scalar == 0.0) {
        throw std::runtime_error("Cannot divide by zero");
    }
    return Vec3(
        x / scalar,
        y / scalar,
        z / scalar);
}

bool Vec3::operator==(const Vec3 &secondV) const {
    return x == secondV.x && y == secondV.y && z == secondV.z;
}

float Vec3::dot(const Vec3 &secondV) const {
    return x * secondV.x + y * secondV.y + z * secondV.z;
}

Vec3 Vec3::cross(const Vec3 &secondV) const {
    return Vec3(
        y*secondV.z - z*secondV.y,
        -(x*secondV.z - z*secondV.x),
        x*secondV.y - y*secondV.x);
}

float Vec3::length() const {
    return sqrt(x*x + y*y + z*z);
}

float Vec3::lengthSquared() const {
    return length()*length();
}

Vec3 Vec3::normalized() const {
    return *this / length();
}


std::size_t Vec3Hash::operator()(const Vec3 &vertex) const {
    std::size_t hx = std::hash<float>{}(vertex.x);
    std::size_t hy = std::hash<float>{}(vertex.y);
    std::size_t hz = std::hash<float>{}(vertex.z);

    return hx ^ (hy << 1) ^ (hz << 2);
};