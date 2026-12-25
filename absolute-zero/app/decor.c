#include "decor.h"
#include "pictures.h"
#include <SDL3/SDL.h>

/* Of the package with the title menu, src/n64/resident/ui/frontend_menus.c
 * and src/n64/resident/save/save_panels.c. */
enum { EMBLEM = 0x3b6, EMBLEM_COLORS = (int)0x800b20b4, MEDAL = 0x3c0, MEDAL_COLORS = (int)0x800b22dc };
enum { SCREEN_WIDTH = 320, SCREEN_HEIGHT = 240 };
typedef struct {
    float r, g, b;
} Shade;

static float mix(float a, float b, float t) { return a + (b - a) * t; }
static float limit(float x, float low, float high) { return x < low ? low : x > high ? high : x; }

static float ramp(float low, float high, float x)
{
    const float t = limit((x - low) / (high - low), 0, 1);
    return t * t * (3 - 2 * t);
}

static uint32_t texel(Shade c, float alpha)
{
    const uint32_t r = (uint32_t)limit(c.r * 255 + .5f, 0, 255), g = (uint32_t)limit(c.g * 255 + .5f, 0, 255);
    const uint32_t b = (uint32_t)limit(c.b * 255 + .5f, 0, 255), a = (uint32_t)limit(alpha * 255 + .5f, 0, 255);
    return r | g << 8 | b << 16 | a << 24;
}

/* ---- Noise ---- */

static float lattice(int x, int y, unsigned seed)
{
    uint32_t h = (uint32_t)x * 0x27d4eb2du ^ (uint32_t)y * 0x165667b1u ^ seed * 0x9e3779b1u;
    h = (h ^ h >> 15) * 0x2c1b3c6du;
    h = (h ^ h >> 12) * 0x297a2d39u;
    return (float)(h >> 16) / 65535.f;
}

/* 0 to 1, repeating after `period` cells if that isn't 0. */
static float noise(float x, float y, int period, unsigned seed)
{
    const int i = (int)SDL_floorf(x), j = (int)SDL_floorf(y);
    float u = x - (float)i, v = y - (float)j;
    u = u * u * (3 - 2 * u);
    v = v * v * (3 - 2 * v);
    int i0 = i, i1 = i + 1, j0 = j, j1 = j + 1;
    if (period) {
        i0 = ((i0 % period) + period) % period, i1 = ((i1 % period) + period) % period;
        j0 = ((j0 % period) + period) % period, j1 = ((j1 % period) + period) % period;
    }
    return mix(mix(lattice(i0, j0, seed), lattice(i1, j0, seed), u), mix(lattice(i0, j1, seed), lattice(i1, j1, seed), u), v);
}

static float layers(float x, float y, int octaves, unsigned seed)
{
    float sum = 0, size = .5f;
    for (int i = 0; i < octaves; ++i, size *= .5f, x *= 2.03f, y *= 2.03f) sum += size * noise(x, y, 0, seed + (unsigned)i);
    return sum;
}

/* Rough rock: folds that run down to the right, as in the game's stone. */
static float rock(float x, float y)
{
    const float bend = 26 * noise(x / 90, y / 90, 0, 5);
    const float along = (x + y * .45f + bend) / 74, across = (y - x * .38f + bend) / 27;
    const float fold = 1 - SDL_fabsf(2 * noise(along, across, 0, 11) - 1);
    const float fine = 1 - SDL_fabsf(2 * noise(along * 2.7f, across * 2.6f, 0, 12) - 1);
    return 9 * fold * fold + 3.6f * fine * fine + 7 * layers(x / 40, y / 40, 4, 20);
}

/* ---- Pictures of the image ---- */

/* A full screen out of the pieces that the game puts side by side. */
static bool screen(const uint8_t *rom, const Pictures *from, unsigned first, uint32_t sheet, Shade *to)
{
    static const struct {
        int16_t x, y;
    } six[] = {{0, 0}, {120, 0}, {220, 0}, {0, 120}, {120, 120}, {220, 120}}, four[] = {{0, 0}, {160, 0}, {0, 120}, {160, 120}};
    const bool halves = first == EMBLEM;
    uint32_t colors[256];
    sheet_colors(rom, sheet, colors);
    for (unsigned i = 0; i < (halves ? SDL_arraysize(four) : SDL_arraysize(six)); ++i) {
        const Drawing *d = pictures_find(from, first + i);
        const int left = halves ? four[i].x : six[i].x, top = halves ? four[i].y : six[i].y;
        if (!d || left + d->width > SCREEN_WIDTH || top + d->height > SCREEN_HEIGHT) return false;
        for (int y = 0; y < d->height; ++y)
            for (int x = 0; x < d->width; ++x) {
                const uint32_t c = colors[drawing_texel(d, x, y)];
                to[(top + y) * SCREEN_WIDTH + left + x] =
                    (Shade){(float)(c & 255) / 255, (float)(c >> 8 & 255) / 255, (float)(c >> 16 & 255) / 255};
            }
    }
    return true;
}

static Shade at(const Shade *p, int x, int y)
{
    x = SDL_clamp(x, 0, SCREEN_WIDTH - 1);
    y = SDL_clamp(y, 0, SCREEN_HEIGHT - 1);
    return p[y * SCREEN_WIDTH + x];
}

/* The pictures have 15-bit colors with dots between them. Even those out
 * where a neighborhood is flat and leave edges alone. */
static bool settle(Shade *p)
{
    Shade *was = SDL_malloc(sizeof *was * SCREEN_WIDTH * SCREEN_HEIGHT);
    if (!was) return false;
    for (int pass = 0; pass < 2; ++pass) {
        SDL_memcpy(was, p, sizeof *was * SCREEN_WIDTH * SCREEN_HEIGHT);
        for (int y = 0; y < SCREEN_HEIGHT; ++y)
            for (int x = 0; x < SCREEN_WIDTH; ++x) {
                const Shade me = at(was, x, y);
                Shade sum = {0};
                float weight = 0;
                for (int j = -1; j <= 1; ++j)
                    for (int i = -1; i <= 1; ++i) {
                        const Shade c = at(was, x + i, y + j);
                        const float far = SDL_fabsf(c.r - me.r) + SDL_fabsf(c.g - me.g) + SDL_fabsf(c.b - me.b);
                        const float w = (i || j ? .8f : 1) * limit(1 - far / .22f, 0, 1);
                        sum.r += w * c.r, sum.g += w * c.g, sum.b += w * c.b;
                        weight += w;
                    }
                p[y * SCREEN_WIDTH + x] = (Shade){sum.r / weight, sum.g / weight, sum.b / weight};
            }
    }
    SDL_free(was);
    return true;
}

/* Between texels: along a curve through them (Catmull and Rom), or, much
 * enlarged, along one that also rounds off their corners (a B-spline). */
static Shade between(const Shade *p, float x, float y, bool round)
{
    x -= .5f;
    y -= .5f;
    const int i = (int)SDL_floorf(x), j = (int)SDL_floorf(y);
    float wx[4], wy[4];
    for (int axis = 0; axis < 2; ++axis) {
        const float t = axis ? y - (float)j : x - (float)i;
        float *w = axis ? wy : wx;
        w[0] = t * (-.5f + t * (1 - .5f * t));
        w[1] = 1 + t * t * (-2.5f + 1.5f * t);
        w[2] = t * (.5f + t * (2 - 1.5f * t));
        w[3] = t * t * (-.5f + .5f * t);
        if (!round) continue;
        const float u = 1 - t;
        w[0] = u * u * u / 6;
        w[1] = (4 + t * t * (3 * t - 6)) / 6;
        w[2] = (4 + u * u * (3 * u - 6)) / 6;
        w[3] = t * t * t / 6;
    }
    Shade s = {0};
    for (int b = 0; b < 4; ++b)
        for (int a = 0; a < 4; ++a) {
            const Shade c = at(p, i + a - 1, j + b - 1);
            const float w = wx[a] * wy[b];
            s.r += w * c.r, s.g += w * c.g, s.b += w * c.b;
        }
    return s;
}

/* ---- The parts ---- */

static bool make(DecorPicture *p, int width, int height)
{
    *p = (DecorPicture){SDL_malloc(sizeof(uint32_t) * (size_t)width * (size_t)height), width, height};
    return p->pixels != NULL;
}

/* Rock under a cold light from the upper left, darker toward the edges, and
 * the emblem of the menus let into it right of the middle. */
static bool wall(DecorPicture *p, const Shade *emblem)
{
    enum { ACROSS = 1920, DOWN = 720 };
    const float unit = (float)WALL_WIDTH / ACROSS;
    float *height = SDL_malloc(sizeof *height * (ACROSS + 1) * (DOWN + 1));
    if (!height || !make(p, ACROSS, DOWN)) {
        SDL_free(height);
        return false;
    }
    for (int y = 0; y <= DOWN; ++y)
        for (int x = 0; x <= ACROSS; ++x) height[y * (ACROSS + 1) + x] = rock((float)x * unit, (float)y * unit);
    /* The emblem's own screen is 4:3. This is its place on the wall. */
    const float scale = 3.25f, left = 640 + 990 - 168 * scale, top = 120 + 350 - 109 * scale;
    for (int y = 0; y < DOWN; ++y)
        for (int x = 0; x < ACROSS; ++x) {
            const float *h = height + y * (ACROSS + 1) + x;
            const float light = limit(.5f + .11f * ((h[0] - h[1]) * .8f + (h[0] - h[ACROSS + 1])), 0, 1.4f);
            const float ux = (float)x * unit, uy = (float)y * unit;
            const float off = SDL_sqrtf(SDL_powf((ux - 1280) / 1150, 2) + SDL_powf((uy - 480) / 640, 2));
            const float dim = mix(1, .22f, ramp(.25f, 1.15f, off)) * (.75f + .5f * layers(ux / 260, uy / 260, 2, 40));
            Shade c = {.118f, .2f, .31f};
            const float k = (.25f + 1.35f * light) * dim;
            c.r *= k, c.g *= k, c.b *= k;
            if (emblem) {
                const float sx = (ux - left) / scale, sy = (uy - top) / scale;
                const float inside = SDL_min(SDL_min(sx, SCREEN_WIDTH - sx), SDL_min(sy, SCREEN_HEIGHT - sy));
                const float in = ramp(1, 58, inside + 26 * (layers(ux / 60, uy / 60, 2, 50) - .4f));
                if (in > 0) {
                    const Shade e = between(emblem, sx, sy, true);
                    const float rough = .9f + .2f * light;
                    c.r = mix(c.r, e.r * rough, in), c.g = mix(c.g, e.g * rough, in), c.b = mix(c.b, e.b * rough, in);
                }
            }
            p->pixels[y * ACROSS + x] = texel(c, 1);
        }
    SDL_free(height);
    return true;
}

/* Fine grain, for the detail that an enlarged picture lacks. */
static bool grain(DecorPicture *p)
{
    enum { SIDE = 256 };
    if (!make(p, SIDE, SIDE)) return false;
    for (int y = 0; y < SIDE; ++y)
        for (int x = 0; x < SIDE; ++x) {
            /* Two sizes of dots, each lit from the upper left. */
            float slope = 0;
            for (int j = -1; j <= 1; ++j)
                for (int i = -1; i <= 1; ++i) {
                    const int u = (x + i + SIDE) % SIDE, v = (y + j + SIDE) % SIDE;
                    slope += (float)((i + j < 0) - (i + j > 0)) * .3f * lattice(u, v, 60);
                }
            for (int j = -2; j <= 2; ++j)
                for (int i = -2; i <= 2; ++i) {
                    const int u = (x + i + SIDE) % SIDE, v = (y + j + SIDE) % SIDE;
                    slope += (float)(i + j) * -.07f * lattice(u, v, 61);
                }
            const float k = limit(slope, -1, 1);
            p->pixels[y * SIDE + x] = texel(k > 0 ? (Shade){.62f, .8f, 1} : (Shade){0, 0, .03f}, SDL_fabsf(k) * (k > 0 ? .11f : .3f));
        }
    return true;
}

/* The parchment of the inventory: stained, darker at its torn edges. Three
 * texels to two units. */
static bool parchment(DecorPicture *p, int width, int height, unsigned seed)
{
    const float tear = height > 100 ? 1 : .6f;
    if (!make(p, width * 3 / 2, height * 3 / 2)) return false;
    for (int y = 0; y < p->height; ++y)
        for (int x = 0; x < p->width; ++x) {
            const float u = ((float)x + .5f) / 1.5f, v = ((float)y + .5f) / 1.5f;
            const float edge = SDL_min(SDL_min(u, (float)width - u), SDL_min(v, (float)height - v));
            /* Long tears, with short ones in them. */
            const float torn = 2 + tear * 15 * SDL_powf(noise(u / 17, v / 17, 0, seed), 2) + tear * 7 * noise(u / 5, v / 5, 0, seed + 1);
            const float in = edge - torn;
            const float stain = layers(u / 70, v / 70, 4, seed + 2), fiber = noise(u / 9, v / 2.2f, 0, seed + 7);
            const float speck = lattice(x, y, seed + 9);
            float k = .60f + .34f * stain + .05f * fiber + .035f * speck;
            k *= mix(.42f, 1, ramp(0, 17 * tear, in));
            p->pixels[y * p->width + x] = texel((Shade){k * .80f, k * .78f, k * .665f}, limit(in * .7f + .5f, 0, 1));
        }
    return true;
}

/* Out of the picture behind the list of saves, where it is largest. */
static bool coin(DecorPicture *p, const Shade *medal)
{
    enum { SIDE = 128 };
    const float center_x = 160.4f, center_y = 116.8f, radius = 57.6f;
    if (!make(p, SIDE, SIDE)) return false;
    for (int y = 0; y < SIDE; ++y)
        for (int x = 0; x < SIDE; ++x) {
            const float u = ((float)x + .5f) / (SIDE / 2) - 1, v = ((float)y + .5f) / (SIDE / 2) - 1;
            const float r = SDL_sqrtf(u * u + v * v) * SIDE / (SIDE - 4);
            Shade c = between(medal, center_x + u * radius * SIDE / (SIDE - 4), center_y + v * radius * SIDE / (SIDE - 4), false);
            /* The ground is stone there. Darker, the dragon stands out when small. */
            const float bright = limit((c.r + c.g + c.b - .9f) / .8f, 0, 1);
            c.r = mix(c.r * .22f, c.r, bright), c.g = mix(c.g * .26f, c.g, bright), c.b = mix(c.b * .42f, c.b, bright);
            p->pixels[y * SIDE + x] = texel(c, limit((1 - r) * SIDE / 2 + .5f, 0, 1));
        }
    return true;
}

bool decor_open(Decor *d, const uint8_t *rom)
{
    static uint64_t keys;
    *d = (Decor){.key = ++keys};
    Shade *emblem = NULL, *medal = NULL;
    Pictures *menus = rom ? pictures_open(rom, PACKAGE_MENUS) : NULL;
    if (menus) {
        emblem = SDL_malloc(sizeof *emblem * SCREEN_WIDTH * SCREEN_HEIGHT);
        medal = SDL_malloc(sizeof *medal * SCREEN_WIDTH * SCREEN_HEIGHT);
        if (emblem && (!screen(rom, menus, EMBLEM, (uint32_t)EMBLEM_COLORS, emblem) || !settle(emblem))) {
            SDL_free(emblem);
            emblem = NULL;
        }
        if (medal && !screen(rom, menus, MEDAL, (uint32_t)MEDAL_COLORS, medal)) {
            SDL_free(medal);
            medal = NULL;
        }
    }
    const bool good = wall(&d->part[DECOR_WALL], emblem) && grain(&d->part[DECOR_GRAIN]) &&
                      parchment(&d->part[DECOR_SHEET], 574, 482, 70) &&
                      parchment(&d->part[DECOR_STRIP], 1180, STRIP_HEIGHT, 90) &&
                      (!medal || coin(&d->part[DECOR_COIN], medal));
    pictures_close(menus);
    SDL_free(emblem);
    SDL_free(medal);
    if (!good) decor_close(d);
    return good;
}

void decor_close(Decor *d)
{
    for (int i = 0; i < DECOR_COUNT; ++i) SDL_free(d->part[i].pixels);
    *d = (Decor){0};
}
