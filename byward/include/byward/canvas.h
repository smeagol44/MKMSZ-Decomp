#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <byward/asset.h>
#include <byward/pacing.h>
#include <byward/scene.h>

// What a game draws on: a logical canvas of 1280 x 720, centered in the
// window at the largest size that fits. Colors are straight RGBA in reading
// order, 0xrrggbbaa.
struct Point { float x, y; };
using Color = uint32_t;

// Texture colors keep the byte order of texels: red in the first byte.
using Tint = uint32_t;
struct Corner {
    Point at;
    float u, v; // 0 to 1
    Tint tint;
};

// Letters shaded from top to bottom, with a dark border and a shadow. Colors
// with an alpha of 0 leave a part out.
struct Ink {
    Color top, bottom;
    Color edge = 0;
    float width = 0; // of the border
    Color drop = 0;
    Point fall = {0, 0}; // from the letters to their shadow
};

// A line of a diagnostics panel.
enum class Tone { Normal, Accent, Muted, Gap, Plot };
struct PanelLine {
    Tone tone;
    std::string text;
    const Meter *plot = nullptr;
};

struct Canvas {
    // Shapes
    virtual void line(Point a, Point b, Color c, float width = 1) = 0;
    virtual void triangle(Point a, Point b, Point d, Color c) = 0;
    virtual void disc(Point p, float radius, Color c) = 0;
    virtual void ellipse(Point p, float rx, float ry, Color c) = 0;
    virtual void box(Point a, Point b, float radius, Color c) = 0;
    virtual void outline(Point a, Point b, float radius, Color c, float width) = 0;
    virtual void wash(Point a, Point b, Color top, Color bottom) = 0;
    // The whole window, whatever its shape.
    virtual void cover(Color top, Color bottom) = 0;
    virtual void clip(Point a, Point b) = 0;
    virtual void unclip() = 0;

    // Text. align is 0 left, .5 center, 1 right, face one of the renderer's
    // fonts. A label is centered and uses the plain built-in font of the
    // diagnostics.
    virtual void text(Point at, float size, Color c, const char *s, float align = 0,
                      float tracking = 0, unsigned face = 0) = 0;
    virtual float measure(const char *s, float size, float tracking = 0, unsigned face = 0) = 0;
    // The same in more than one color.
    virtual void letters(Point at, float size, const Ink &ink, const char *s, float align = 0,
                         float tracking = 0, unsigned face = 0) = 0;
    virtual void label(Point at, float size, Color c, const char *s) = 0;
    // An SVG, centered, at the given height. The asset has to stay in memory.
    virtual void mark(const Asset &svg, Point center, float height, float alpha) = 0;

    // Textures live in numbered slots of the game's choosing. load() copies
    // w * h pixels into the corner of a texture of side * tall, but only if
    // the key or the size differ from what the slot holds.
    enum { TEXTURES = 64 };
    virtual void load(unsigned slot, uint64_t key, const uint32_t *pixels, int side, int tall, int w, int h) = 0;
    virtual void quads(unsigned slot, const std::vector<Corner> &corners) = 0; // four each, clockwise
    virtual void sprite(unsigned slot, Point a, Point b, Point uv0, Point uv1, Tint tint = 0xffffffff) = 0;
    // Hard texel edges for what follows. Off at the start of a frame.
    virtual void crisp(bool on) = 0;
    // A picture between a and b, from a slot that holds all its textures.
    virtual void scene(unsigned slot, Point a, Point b, const SceneLook &look, const SceneQuad *quads,
                       std::size_t count) = 0;

    // Diagnostics, in window units rather than on the logical canvas. pivot
    // is the point of the panel, from 0,0 to 1,1, that goes to `at`.
    virtual Point window() const = 0;
    virtual const char *backend() const = 0;
    virtual void panel(const char *id, Point at, Point pivot, const std::vector<PanelLine> &lines) = 0;
protected:
    ~Canvas() = default;
};
