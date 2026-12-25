#pragma once
#include "decor.h"
#include "letters.h"
#include <byward/canvas.h>
#include <string>

// How the menus and what a run shows beside its stage look: the game's own
// screens, taken further. Carved stone behind steel frames, the italic
// capitals of its menus, yellow for the chosen line with the dragon turning
// beside it, and dark ink on parchment for what is explained.
namespace style {
constexpr Color WHITE = 0xf2f6faff, STEEL = 0xa9bfd6ff, DIM = 0x7f96b0ff, YELLOW = 0xffee28ff, ICE = 0x8fdcffff,
                INK = 0x241f18ff, RUST = 0x7c1d10ff, AMBER = 0xffb347ff, GREEN = 0x7be87bff;
constexpr float MIDDLE = 640;

Color fade(Color c, float alpha);
std::string capitals(std::string s);

struct Line {
    std::string label, value;
    bool chosen = false, steps = false, open = true, centered = false;
    float size = 27;
    bool exact = false; // a name that somebody gave: not in capitals
};

struct Style {
    Canvas &c;
    const Decor *decor; // or NULL
    bool clear;         // one clear typeface instead of the game's shapes
    double time;

    unsigned face(Typeface f) const { return clear ? FACE_CLEAR : f; }
    // Names as the game writes them, all in capitals.
    std::string name(const std::string &s) const { return clear ? s : capitals(s); }

    // Text around the height y, whatever the typeface.
    void words(Point at, float size, Color tint, const std::string &s, Typeface f = FACE_PLAIN, float align = 0,
               float tracking = 0) const;
    void letters(Point at, float size, const Ink &ink, const std::string &s, Typeface f, float align = 0,
                 float tracking = 0) const;
    float measure(const std::string &s, float size, Typeface f = FACE_PLAIN, float tracking = 0) const;
    std::string clip(std::string s, float size, float width, Typeface f = FACE_PLAIN, bool keep_end = false) const;
    // Lines of at most `width`, the first around y. Returns the height below.
    float paragraph(Point at, float size, float width, Color tint, const std::string &s, Typeface f = FACE_STORY) const;

    void wall(float a, float light) const; // light: 1 as it is, less behind much text
    void plate(Point a, Point b, float alpha, float depth = .74f) const;
    // length: how much of it from the left, 1 for all.
    void parchment(DecorPart part, Point a, Point b, float alpha, float length = 1) const;
    void medal(Point center, float size, float a) const;
    void bar(Point a, Point b, float alpha) const; // behind the chosen line
    void arrows(float left, float right, float y, Color tint) const;
    void gauge(Point a, Point b, unsigned done, unsigned all, float alpha) const;

    void title(Point at, float size, const std::string &s, float align, float a) const;
    void row(Point a, Point b, const Line &r, float alpha, float settled, bool blink) const;
    // What the chosen line leads to, or news in its place.
    enum Tone { NOTE, GOOD, BAD };
    void note(const std::string &s, Tone tone, float y, float a) const;
    struct Key { std::string key, word; };
    void keys(const Key *keys, int count, float a) const;
};
// Screens come up from the dark in a few steps, as the game's do.
float steps(float shown);
}
