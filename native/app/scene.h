#pragma once
#include "simulation.h"

// Logical 1280 x 720 canvas. Colors are straight RGBA in reading order.
struct Point { float x, y; };
using Color = uint32_t;
struct Canvas {
    virtual void line(Point a, Point b, Color c, float width = 1) = 0;
    virtual void triangle(Point a, Point b, Point d, Color c) = 0;
    virtual void disc(Point p, float radius, Color c) = 0;
    virtual void wash(Point a, Point b, Color top, Color bottom) = 0;
protected:
    ~Canvas() = default;
};
void night_signal(Canvas &canvas, const View &view);
