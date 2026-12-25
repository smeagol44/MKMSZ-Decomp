#include <byward/lettering.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <unordered_map>
#include <vector>
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wconversion"
#endif
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include <imstb_truetype.h>
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace {
struct Face {
    stbtt_fontinfo info{};
    bool usable = false;
    float capital = 1; // height of an H in units of the font
};
struct Ink { int left, bottom, right, top; };
using Coverage = std::vector<float>;
constexpr std::size_t KEPT = 1u << 23; // pixels of finished pictures
constexpr int LARGEST = 4096;

// Every character, or an empty list if the text isn't valid UTF-8.
std::vector<int> characters(const char *s)
{
    std::vector<int> out;
    while (*s) {
        const auto lead = static_cast<unsigned char>(*s++);
        int more = lead < 0x80 ? 0 : lead >> 5 == 6 ? 1 : lead >> 4 == 14 ? 2 : lead >> 3 == 30 ? 3 : -1;
        if (more < 0) return {};
        int code = more ? lead & (0x3f >> more) : lead;
        for (; more; --more, ++s) {
            if ((static_cast<unsigned char>(*s) & 0xc0) != 0x80) return {};
            code = code << 6 | (*s & 0x3f);
        }
        out.push_back(code);
    }
    return out;
}

// The ink of a word that starts at 0 on the baseline.
bool measure(const Face &f, const std::vector<int> &word, Ink &ink)
{
    int pen = 0;
    bool any = false;
    for (std::size_t i = 0; i < word.size(); ++i) {
        const int glyph = stbtt_FindGlyphIndex(&f.info, word[i]);
        if (!glyph) return false;
        int x0, y0, x1, y1, advance, bearing;
        if (stbtt_GetGlyphBox(&f.info, glyph, &x0, &y0, &x1, &y1) && x1 > x0) {
            ink = any ? Ink{std::min(ink.left, pen + x0), std::min(ink.bottom, y0), std::max(ink.right, pen + x1), std::max(ink.top, y1)}
                      : Ink{pen + x0, y0, pen + x1, y1};
            any = true;
        }
        stbtt_GetGlyphHMetrics(&f.info, glyph, &advance, &bearing);
        pen += advance;
        if (i + 1 < word.size()) pen += stbtt_GetCodepointKernAdvance(&f.info, word[i], word[i + 1]);
    }
    return any;
}

bool open_face(Face &f, Asset file)
{
    const int start = stbtt_GetFontOffsetForIndex(file.bytes, 0);
    Ink h;
    if (start < 0 || !stbtt_InitFont(&f.info, file.bytes, start) || !(measure(f, {'H'}, h) || measure(f, {'0'}, h))) return false;
    f.capital = float(std::max(1, h.top));
    return true;
}

// The most of what lies within `reach`, less further out if soft.
Coverage spread(const Coverage &from, int w, int h, float reach, bool soft)
{
    const int r = int(std::ceil(reach));
    std::vector<std::pair<std::pair<int, int>, float>> brush;
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            const float away = std::sqrt(float(x * x + y * y));
            const float weight = soft ? 1 - away / (reach + 1) : std::min(1.f, reach + 1 - away);
            if (weight > 0) brush.push_back({{x, y}, soft ? weight * weight * (3 - 2 * weight) : weight});
        }
    Coverage out(from.size());
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const float ink = from[std::size_t(y * w + x)];
            if (ink <= 0) continue;
            // What is covered all around spreads nothing its neighbors don't.
            if (x && y && x + 1 < w && y + 1 < h && ink >= 1 && from[std::size_t(y * w + x - 1)] >= 1 &&
                from[std::size_t(y * w + x + 1)] >= 1 && from[std::size_t((y - 1) * w + x)] >= 1 &&
                from[std::size_t((y + 1) * w + x)] >= 1) {
                out[std::size_t(y * w + x)] = 1;
                continue;
            }
            for (const auto &b : brush) {
                const int u = x + b.first.first, v = y + b.first.second;
                if (u < 0 || v < 0 || u >= w || v >= h) continue;
                float &to = out[std::size_t(v * w + u)];
                to = std::max(to, ink * b.second);
            }
        }
    return out;
}

// Lay a color under or over what is there, straight alpha.
void lay(std::vector<uint32_t> &out, const Coverage &ink, int w, int h, uint32_t color, int dx, int dy)
{
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const int u = x - dx, v = y - dy;
            if (u < 0 || v < 0 || u >= w || v >= h) continue;
            const float a = ink[std::size_t(v * w + u)] * float(color >> 24) / 255;
            if (a <= 0) continue;
            uint32_t &to = out[std::size_t(y * w + x)];
            const float b = float(to >> 24) / 255 * (1 - a), all = a + b;
            uint32_t mixed = uint32_t(std::lround(255 * all)) << 24;
            for (int k = 0; k < 24; k += 8) {
                const float over = float(color >> k & 255), under = float(to >> k & 255);
                mixed |= uint32_t(std::lround((over * a + under * b) / all)) << k;
            }
            to = mixed;
        }
}
}

struct Lettering {
    std::vector<Face> faces;
    std::unordered_map<std::string, std::vector<uint32_t>> made;
    std::size_t kept = 0;
};

// stb_truetype trusts the tables that it reads. Check at least that they are
// there and inside the file, which sorts out other files and cut ones.
bool lettering_accepts(Asset file)
{
    const unsigned char *p = file.bytes;
    if (!p || file.size < 12) return false;
    auto word = [&](std::size_t at) { return uint32_t(p[at]) << 24 | uint32_t(p[at+1]) << 16 | uint32_t(p[at+2]) << 8 | p[at+3]; };
    const uint32_t kind = word(0);
    if (kind != 0x00010000 && kind != 0x74727565 && kind != 0x4f54544f) return false; // TrueType, 'true', 'OTTO'
    const std::size_t tables = std::size_t(p[4]) << 8 | p[5];
    if (file.size < 12 + 16*tables) return false;
    for (std::size_t i = 0; i < tables; ++i) {
        const std::size_t from = word(12 + 16*i + 8), length = word(12 + 16*i + 12);
        if (from > file.size || length > file.size - from) return false;
    }
    Face f;
    return open_face(f, file);
}

Lettering *lettering_open(const Asset *files, unsigned count)
{
    auto l = new (std::nothrow) Lettering;
    if (!l) return nullptr;
    l->faces.resize(count);
    for (unsigned i = 0; i < count; ++i) {
        Face &f = l->faces[i];
        f.usable = lettering_accepts(files[i]) && open_face(f, files[i]);
    }
    return l;
}

void lettering_close(Lettering *l) { delete l; }

bool lettering_has(const Lettering *l, unsigned face, const char *text)
{
    Ink ink;
    const auto word = characters(text);
    return face < l->faces.size() && l->faces[face].usable && !word.empty() && measure(l->faces[face], word, ink);
}

const uint32_t *lettering_draw(Lettering *l, const Letter *letter)
{
    const Letter &a = *letter;
    const int w = a.width, h = a.height;
    if (a.face >= l->faces.size() || !l->faces[a.face].usable || w < 1 || h < 1 || w > LARGEST || h > LARGEST) return nullptr;
    char numbers[256];
    const int length = std::snprintf(numbers, sizeof numbers, "%u %d %d %.3f %.3f %.3f %.3f %d%d%d %x %x %x %.3f %.3f %.3f ", a.face, w, h,
                                    double(a.left), double(a.right), double(a.top), double(a.bottom), a.mark, a.natural, a.soft, a.fill,
                                    a.edge, a.drop, double(a.edge_width), double(a.drop_x), double(a.drop_y));
    if (length < 0) return nullptr;
    const std::string key = std::string(numbers) + a.text;
    const auto known = l->made.find(key);
    if (known != l->made.end()) return known->second.data();

    const Face &f = l->faces[a.face];
    const auto word = characters(a.text);
    Ink ink;
    if (word.empty() || !measure(f, word, ink)) return nullptr;
    float down = (a.bottom - a.top) / (a.mark ? float(std::max(1, ink.top - ink.bottom)) : f.capital);
    const float room = std::max(0.f, a.right - a.left), wide = float(ink.right - ink.left);
    float across = room / wide;
    if (a.natural) {
        if (a.mark) down = across = std::min(down, across);
        else across = std::min(across * 1.12f, down);
    }
    if (!(down > 0) || !(across > 0)) return nullptr;
    const float start = (a.left + a.right - across * float(ink.left + ink.right)) / 2;
    const float base = a.mark ? (a.top + a.bottom + down * float(ink.top + ink.bottom)) / 2 : a.bottom;

    Coverage body(std::size_t(w) * std::size_t(h));
    std::vector<unsigned char> piece;
    float pen = start;
    for (std::size_t i = 0; i < word.size(); ++i) {
        const int glyph = stbtt_FindGlyphIndex(&f.info, word[i]);
        const float sub = pen - std::floor(pen), rise = base - std::floor(base);
        int x0, y0, x1, y1, advance, bearing;
        stbtt_GetGlyphBitmapBoxSubpixel(&f.info, glyph, across, down, sub, rise, &x0, &y0, &x1, &y1);
        const int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0 && gw <= LARGEST && gh <= LARGEST) {
            piece.assign(std::size_t(gw) * std::size_t(gh), 0);
            stbtt_MakeGlyphBitmapSubpixel(&f.info, piece.data(), gw, gh, gw, across, down, sub, rise, glyph);
            for (int y = 0; y < gh; ++y)
                for (int x = 0; x < gw; ++x) {
                    const int u = x + x0 + int(std::floor(pen)), v = y + y0 + int(std::floor(base));
                    if (u < 0 || v < 0 || u >= w || v >= h) continue;
                    float &to = body[std::size_t(v * w + u)];
                    to = std::max(to, float(piece[std::size_t(y * gw + x)]) / 255);
                }
        }
        stbtt_GetGlyphHMetrics(&f.info, glyph, &advance, &bearing);
        pen += across * float(advance);
        if (i + 1 < word.size()) pen += across * float(stbtt_GetCodepointKernAdvance(&f.info, word[i], word[i + 1]));
    }
    std::vector<uint32_t> out(body.size());
    const bool edged = a.edge >> 24 && a.edge_width > 0;
    const Coverage around = edged ? spread(body, w, h, a.edge_width, a.soft) : Coverage{};
    if (a.drop >> 24) lay(out, edged && !a.soft ? around : body, w, h, a.drop, int(std::lround(a.drop_x)), int(std::lround(a.drop_y)));
    if (edged) lay(out, around, w, h, a.edge, 0, 0);
    lay(out, body, w, h, a.fill, 0, 0);

    if (l->kept + out.size() > KEPT) {
        l->made.clear();
        l->kept = 0;
    }
    l->kept += out.size();
    return l->made.emplace(key, std::move(out)).first->second.data();
}

LetterSource lettering_source(Lettering *l)
{
    return {[](void *context, const Letter *letter) { return lettering_draw(static_cast<Lettering *>(context), letter); }, l};
}
