#ifndef GEOMETRY_LAB2_SCREENVERTEX_HPP
#define GEOMETRY_LAB2_SCREENVERTEX_HPP

struct ScreenVertex {
  float x, y, depth;
    float inverseW = 1.0f;
};

#endif //GEOMETRY_LAB2_SCREENVERTEX_HPP
