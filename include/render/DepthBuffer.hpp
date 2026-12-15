#ifndef GEOMETRY_LAB2_DEPTHBUFFER_HPP
#define GEOMETRY_LAB2_DEPTHBUFFER_HPP

#include <vector>

#include "Canvas.hpp"

class Canvas;
struct PixelColor;

class DepthBuffer {
public:
    DepthBuffer(const Canvas& canvas);

    void clear();
    bool testAndSet(PixelPoint point, float depth);

private:
    int width, height;
    std::vector<float> depths;
};

#endif //GEOMETRY_LAB2_DEPTHBUFFER_HPP
;