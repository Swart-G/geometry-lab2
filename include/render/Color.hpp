#ifndef GEOMETRY_LAB2_COLOR_HPP
#define GEOMETRY_LAB2_COLOR_HPP

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "render/Canvas.hpp"

struct Color {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;

    Color operator*(float intensity) const {
        return {r * intensity, g * intensity, b * intensity};
    }

    Color operator*(const Color& color) const {
        return {r * color.r, g * color.g, b * color.b};
    }

    Color operator+(const Color& color) const {
        return {r + color.r, g + color.g, b + color.b};
    }

    PixelColor toPixelColor() const {
        return {toByte(r), toByte(g), toByte(b)};
    }

private:
    static std::uint8_t toByte(float channel) {
        if (std::isnan(channel)) {
            return 0;
        }

        const float clamped = std::clamp(channel, 0.0f, 1.0f);
        return static_cast<std::uint8_t>(std::lround(clamped * 255.0f));
    }
};

#endif // GEOMETRY_LAB2_COLOR_HPP
