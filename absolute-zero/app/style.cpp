// The look that the menus share. No SDL video, GPU or ImGui here.
#include "style.h"
#include "draw.h"
#include <algorithm>
#include <cmath>

namespace style {
Color fade(Color c, float alpha)
{
    return (c & 0xffffff00u) | Color(float(c & 255) * std::clamp(alpha, 0.f, 1.f) + .5f);
}

std::string capitals(std::string s)
{
    for (char &c : s)
        if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
    return s;
}

float steps(float shown) { return std::ceil(std::clamp(shown, 0.f, 1.f) * 4) / 4; }

// The middle of a capital letter, in parts of the size.
static float center_of(unsigned face)
{
    static const float centers[FACE_COUNT] = {.464f, .523f, .494f, .494f, .499f, .5f};
    return centers[face];
}

// The clear typeface is there to be read, so small print grows.
static float grown(bool clear, float size) { return clear && size < 21 ? size + 2 : size; }

static const DecorPicture *part_of(const Decor *d, DecorPart part)
{
    return d && d->part[part].pixels ? &d->part[part] : nullptr;
}

static unsigned load(Canvas &c, const Decor *d, DecorPart part)
{
    const DecorPicture &p = d->part[part];
    const unsigned slot = DECOR + unsigned(part);
    c.load(slot, d->key, p.pixels, p.width, p.height, p.width, p.height);
    return slot;
}

/* ---- Text ---- */

void Style::letters(Point at, float size, const Ink &ink, const std::string &s, Typeface f, float align, float tracking) const
{
    size = grown(clear, size);
    c.letters({at.x, at.y - center_of(face(f)) * size}, size, ink, s.c_str(), align, tracking, face(f));
}

void Style::words(Point at, float size, Color tint, const std::string &s, Typeface f, float align, float tracking) const
{
    size = grown(clear, size);
    c.text({at.x, at.y - center_of(face(f)) * size}, size, tint, s.c_str(), align, tracking, face(f));
}

float Style::measure(const std::string &s, float size, Typeface f, float tracking) const
{
    return c.measure(s.c_str(), grown(clear, size), tracking, face(f));
}

// Shorten a path from the left, so that its end stays readable.
std::string Style::clip(std::string s, float size, float width, Typeface f, bool keep_end) const
{
    if (measure(s, size, f) <= width) return s;
    auto cut = [&](size_t n) {
        while (n && n < s.size() && (s[n] & 0xc0) == 0x80) --n;
        return n;
    };
    auto part = [&](size_t n) { return keep_end ? "..." + s.substr(cut(s.size() - n)) : s.substr(0, cut(n)) + "..."; };
    size_t low = 0, high = s.size();
    while (low + 1 < high) {
        const size_t n = (low + high) / 2;
        (measure(part(n), size, f) <= width ? low : high) = n;
    }
    return part(low);
}

float Style::paragraph(Point at, float size, float width, Color tint, const std::string &s, Typeface f) const
{
    std::string line;
    for (size_t from = 0; from < s.size();) {
        const size_t space = s.find(' ', from), end = space == std::string::npos ? s.size() : space;
        const std::string word = s.substr(from, end - from), longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && measure(longer, size, f) > width) {
            words(at, size, tint, line, f);
            at.y += size * 1.25f;
            line = word;
        } else line = longer;
        from = end + 1;
    }
    words(at, size, tint, clip(line, size, width, f), f);
    return at.y + size * 1.25f;
}

/* ---- Materials ---- */

void Style::wall(float a, float light) const
{
    if (a <= 0) return;
    const Point window = c.window();
    const float unit = std::max(1280 / window.x, 720 / window.y);
    if (part_of(decor, DECOR_WALL)) {
        const float x = WALL_WIDTH / 2.f, y = WALL_HEIGHT / 2.f;
        const Tint tint = 0xffffff | Tint(a * 255 + .5f) << 24;
        c.sprite(load(c, decor, DECOR_WALL), {640 - x, 360 - y}, {640 + x, 360 + y}, {0, 0}, {1, 1}, tint);
        // A texel of the grain is a pixel, as long as that can be seen.
        const float side = float(decor->part[DECOR_GRAIN].width) * std::min(unit, 1.f);
        std::vector<Corner> tiles;
        for (float v = 360 - window.y * unit / 2; v < 360 + window.y * unit / 2; v += side)
            for (float u = 640 - window.x * unit / 2; u < 640 + window.x * unit / 2; u += side)
                for (auto &k : {Point{0, 0}, Point{1, 0}, Point{1, 1}, Point{0, 1}})
                    tiles.push_back({{u + k.x * side, v + k.y * side}, k.x, k.y, tint});
        c.quads(load(c, decor, DECOR_GRAIN), tiles);
    } else c.cover(fade(0x1a3454ff, a), fade(0x04080fff, a));
    if (light < 1) c.cover(fade(0x01040aff, (1 - light) * a), fade(0x01040aff, (1 - light) * a));
}

// A recess in the stone with a steel rim, its corners cut off.
void Style::plate(Point a, Point b, float alpha, float depth) const
{
    constexpr float CUT = 9;
    const Color top = fade(0x050c18ff, alpha * depth), bottom = fade(0x0b1a30ff, alpha * depth);
    c.wash({a.x + CUT, a.y}, {b.x - CUT, b.y}, top, bottom);
    c.wash({a.x, a.y + CUT}, {a.x + CUT, b.y - CUT}, top, bottom);
    c.wash({b.x - CUT, a.y + CUT}, {b.x, b.y - CUT}, top, bottom);
    c.triangle({a.x + CUT, a.y}, {a.x + CUT, a.y + CUT}, {a.x, a.y + CUT}, top);
    c.triangle({b.x - CUT, a.y}, {b.x, a.y + CUT}, {b.x - CUT, a.y + CUT}, top);
    c.triangle({a.x, b.y - CUT}, {a.x + CUT, b.y - CUT}, {a.x + CUT, b.y}, bottom);
    c.triangle({b.x - CUT, b.y - CUT}, {b.x, b.y - CUT}, {b.x - CUT, b.y}, bottom);
    auto rim = [&](float in, Color lit, Color low, float width) {
        const float l = a.x + in, t = a.y + in, r = b.x - in, u = b.y - in, k = CUT - in * .4f;
        const Point p[8] = {{l, u - k}, {l, t + k}, {l + k, t}, {r - k, t}, {r, t + k}, {r, u - k}, {r - k, u}, {l + k, u}};
        for (int i = 0; i < 8; ++i) c.line(p[i], p[(i + 1) % 8], fade(i < 3 ? lit : low, alpha), width);
    };
    rim(1.5f, 0x01030860, 0x010308a0, 4.5f);
    rim(0, 0xb9cfe4ff, 0x6d87a4ff, 1.6f);
    rim(4.5f, 0x4a617dc0, 0x7f98b4c0, 1);
}

void Style::parchment(DecorPart part, Point a, Point b, float alpha, float length) const
{
    if (!part_of(decor, part)) {
        c.box(a, b, 0, fade(0xaaa58dff, alpha));
        return;
    }
    const Tint light = 0xffffff | Tint(std::clamp(alpha, 0.f, 1.f) * 255 + .5f) << 24;
    const Tint shade = Tint(std::clamp(alpha, 0.f, 1.f) * 120 + .5f) << 24;
    const unsigned slot = load(c, decor, part);
    c.sprite(slot, {a.x + 5, a.y + 6}, {b.x + 5, b.y + 6}, {0, 0}, {length, 1}, shade);
    c.sprite(slot, a, b, {0, 0}, {length, 1}, light);
}

// The medallion that turns beside a chosen line, in the game's eighteen
// steps. Without the player's image, a splinter of ice.
void Style::medal(Point p, float size, float a) const
{
    constexpr int STEPS = 18;
    const int step = int(std::fmod(time / 1.1, 1.) * STEPS);
    const float turn = 3.14159265f * float(step) / STEPS, wide = std::cos(turn), r = size / 2;
    const Tint alpha = Tint(std::clamp(a, 0.f, 1.f) * 255 + .5f) << 24;
    if (part_of(decor, DECOR_COIN)) {
        const unsigned slot = load(c, decor, DECOR_COIN);
        const float w = std::max(std::fabs(wide), .1f) * r, rim = std::sin(turn) * r * .16f * (wide < 0 ? -1.f : 1.f);
        auto face = [&](float x, Tint tint) { c.sprite(slot, {p.x + x - w, p.y - r}, {p.x + x + w, p.y + r}, {0, 0}, {1, 1}, tint); };
        c.sprite(slot, {p.x - w + 2, p.y - r + 3}, {p.x + w + 2, p.y + r + 3}, {0, 0}, {1, 1}, alpha / 2 & 0xff000000);
        // Its edge, a few times behind the face.
        for (int i = 4; i > 0; --i) face(rim * float(i) / 4, 0x6a4a30 | alpha);
        const Tint light = Tint(255 - 70 * std::sin(turn));
        face(0, light | light << 8 | 0xff0000 | alpha);
        return;
    }
    const float w = r * .56f, x = p.x + w * wide;
    const Color left = fade(step < STEPS / 2 ? 0xd9f4ffff : 0x5fb6e6ff, a), right = fade(step < STEPS / 2 ? 0x3f93cbff : 0xa8e2ffff, a);
    c.triangle({p.x, p.y - r}, {x, p.y}, {p.x - w, p.y}, left);
    c.triangle({p.x - w, p.y}, {x, p.y}, {p.x, p.y + r}, fade(left, .78f));
    c.triangle({p.x, p.y - r}, {p.x + w, p.y}, {x, p.y}, right);
    c.triangle({x, p.y}, {p.x + w, p.y}, {p.x, p.y + r}, fade(right, .78f));
}

void Style::bar(Point a, Point b, float alpha) const
{
    c.wash(a, b, fade(0x5f74f590, alpha), fade(0x2438b0a0, alpha));
    c.line({a.x, a.y}, {b.x, a.y}, fade(0xb9c4ffb0, alpha), 1);
    c.line({a.x, b.y}, {b.x, b.y}, fade(0x080c3cc0, alpha), 1);
}

void Style::arrows(float left, float right, float y, Color tint) const
{
    const Color drop = fade(0x000000ff, float(tint & 255) / 255 * .8f);
    for (int pass = 0; pass < 2; ++pass) {
        const float o = pass ? 0.f : 2.f;
        const Color c_ = pass ? tint : drop;
        c.triangle({left - 6 + o, y + o}, {left + 6 + o, y - 8 + o}, {left + 6 + o, y + 8 + o}, c_);
        c.triangle({right + 6 + o, y + o}, {right - 6 + o, y + 8 + o}, {right - 6 + o, y - 8 + o}, c_);
    }
}

// As the bars of the status display: gold around teal.
void Style::gauge(Point a, Point b, unsigned done, unsigned all, float alpha) const
{
    c.box(a, b, 0, fade(0x04080eff, alpha));
    if (done && all) {
        const Point to{a.x + (b.x - a.x) * float(done) / float(all), b.y};
        c.wash(a, to, fade(0x5fd6c8ff, alpha), fade(0x0c5a5aff, alpha));
    }
    for (unsigned i = 1; i < all; ++i) {
        const float x = a.x + (b.x - a.x) * float(i) / float(all);
        c.line({x, a.y}, {x, b.y}, fade(0x04080ec0, alpha), 1);
    }
    c.outline({a.x - 1.5f, a.y - 1.5f}, {b.x + 1.5f, b.y + 1.5f}, 0, fade(0xc9963aff, alpha), 1.6f);
}

/* ---- Lines ---- */

void Style::title(Point at, float size, const std::string &s, float align, float a) const
{
    // The glow and the steel of the game's title.
    for (int i = 6; i > 0; --i)
        letters(at, size, {0, 0, fade(0x2f9be60b, a), size * .036f * float(i)}, name(s), FACE_ROMAN, align, size * .04f);
    letters(at, size, {fade(0xe9f6ffff, a), fade(0x5fa4d4ff, a), fade(0x041426ff, a), size * .035f,
                       fade(0x000000c0, a), {size * .05f, size * .07f}}, name(s), FACE_ROMAN, align, size * .04f);
}

void Style::row(Point a, Point b, const Line &r, float alpha, float settled, bool blink) const
{
    const float y = (a.y + b.y) / 2, size = r.size;
    if (!r.open) alpha *= .42f;
    if (r.chosen) bar({a.x, y - size * .72f}, {b.x, y + size * .72f}, alpha);
    // White for an instant, then yellow: the choice is felt without a slide.
    const bool hot = r.chosen && (settled < .05f || (blink && std::fmod(time, .064) < .032));
    const Ink plain{fade(0xffffffff, alpha), fade(0xaebfd0ff, alpha), 0, 0, fade(0x000000ff, alpha), {2, 2.5f}};
    const Ink chosen{fade(0xffff3cff, alpha), fade(0xc8a800ff, alpha), fade(0x1a1400ff, alpha), 1.2f, fade(0x000000ff, alpha), {2.5f, 3}};
    const Ink &ink = hot || !r.chosen ? plain : chosen;
    const float coin = std::min(size * 1.55f, (b.y - a.y) + 8);
    if (r.centered) {
        letters({(a.x + b.x) / 2, y}, size, ink, name(r.label), FACE_ITALIC, .5f, .6f);
        if (r.chosen)
            for (float x : {a.x + coin * .8f, b.x - coin * .8f}) medal({x, y}, coin, alpha);
        return;
    }
    letters({a.x + 52, y}, size, ink, r.exact ? r.label : name(r.label), FACE_ITALIC, 0, .6f);
    if (r.chosen) medal({a.x + 24, y}, coin, alpha);
    if (r.value.empty()) return;
    const float center = a.x + (b.x - a.x) * .75f, half = (b.x - a.x) * .25f - 18;
    const std::string value = clip(r.exact ? r.value : name(r.value), size * .82f, 2 * half - 30, FACE_PLAIN);
    letters({center, y}, size * .82f, {ink.top, ink.bottom, 0, 0, ink.drop, {1.5f, 2}}, value, FACE_PLAIN, .5f, .8f);
    if (r.chosen && r.steps && r.open) arrows(center - half, center + half, y, fade(hot ? WHITE : YELLOW, alpha));
}

void Style::note(const std::string &s, Tone tone, float y, float a) const
{
    if (s.empty()) return;
    const float size = 19, wide = std::min(measure(s, size, FACE_PLAIN), 1060.f), w = std::max(wide / 2 + 48, 250.f);
    const Color ink = tone == BAD ? RUST : INK;
    // As much of the strip as the words need: its left end, and turned over
    // once more as the right one.
    const Point from{MIDDLE - w, y - STRIP_HEIGHT / 2.f}, to{MIDDLE + w, y + STRIP_HEIGHT / 2.f};
    parchment(DECOR_STRIP, from, {MIDDLE, to.y}, a, w / 1180);
    parchment(DECOR_STRIP, {to.x, from.y}, {MIDDLE, to.y}, a, w / 1180);
    words({MIDDLE, y}, size, fade(ink, a), clip(s, size, 1060, FACE_PLAIN), FACE_PLAIN, .5f);
}

void Style::keys(const Key *keys, int count, float a) const
{
    const float size = 18, y = 694;
    float width = 0;
    for (int i = 0; i < count; ++i)
        width += measure(name(keys[i].key), size, FACE_BLOCK) + 10 + measure(name(keys[i].word), size) + (i ? 40 : 0);
    float x = MIDDLE - width / 2;
    for (int i = 0; i < count; ++i) {
        const std::string key = name(keys[i].key), word = name(keys[i].word);
        letters({x, y}, size, {fade(0xffff3cff, a), fade(0xd2b400ff, a), 0, 0, fade(0x000000ff, a), {1.5f, 1.5f}}, key, FACE_BLOCK);
        x += measure(key, size, FACE_BLOCK) + 10;
        letters({x, y}, size, {fade(WHITE, a), fade(WHITE, a), 0, 0, fade(0x000000ff, a), {1.5f, 1.5f}}, word, FACE_PLAIN);
        x += measure(word, size) + 40;
    }
}
}
