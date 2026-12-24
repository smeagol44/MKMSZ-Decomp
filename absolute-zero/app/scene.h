#pragma once
#include "simulation.h"
#include "art.h"
struct Front;

// Logical 1280 x 720 canvas. Colors are straight RGBA in reading order.
struct Point { float x, y; };
using Color = uint32_t;
struct Canvas {
    virtual void line(Point a, Point b, Color c, float width = 1) = 0;
    virtual void triangle(Point a, Point b, Point d, Color c) = 0;
    virtual void disc(Point p, float radius, Color c) = 0;
    virtual void wash(Point a, Point b, Color top, Color bottom) = 0;
    // Everything below serves the front end. align is 0 left, .5 center, 1 right.
    virtual void box(Point a, Point b, float radius, Color c) = 0;
    virtual void outline(Point a, Point b, float radius, Color c, float width) = 0;
    virtual void text(Point at, float size, Color c, const char *s, float align = 0,
                      float tracking = 0, bool strong = false) = 0;
    virtual float measure(const char *s, float size, float tracking = 0, bool strong = false) = 0;
    // One of the official marks, centered, at the given height.
    virtual void mark(Art art, Point center, float height, float alpha) = 0;
    // The whole window, whatever its shape.
    virtual void cover(Color top, Color bottom) = 0;
protected:
    ~Canvas() = default;
};
void night_signal(Canvas &canvas, const View &view);
void front_end(Canvas &canvas, const Front &front);
