#include "preview.h"
#include <byward/files.h>
#include <SDL3/SDL.h>

/* Only on an explicit save. A small nearest-texel rendering of the sorted
 * quad queue avoids a GPU readback, waits and any menu drawn over the game.
 * Keep the aspect ratio, cropping the sides of very wide views. */
typedef struct {
    float x, y, depth, u, v;
} Point2;

static Point2 project(SceneCorner p, float unit)
{
    float d = 1 / p.z;
    return (Point2){STILL_W / 2 + unit * p.x * d, STILL_H / 2 + unit * p.y * d, d, p.u * d, p.v * d};
}

static uint32_t blend(uint32_t back, uint32_t texel, uint32_t tint, bool light)
{
    unsigned alpha = (texel >> 24) * (tint >> 24) / 255;
    if (!alpha) return back;
    uint32_t color = 0xff000000;
    for (unsigned k = 0; k < 24; k += 8) {
        unsigned front = (texel >> k & 255) * (tint >> k & 255) / 255;
        unsigned old = back >> k & 255;
        unsigned part = (front * alpha + old * (light ? 255u : 255u - alpha)) / 255;
        color |= SDL_min(part, 255u) << k;
    }
    return color;
}

static void triangle(Still *s, const QueueView *q, const SceneQuad *face, Point2 a, Point2 b, Point2 c)
{
    const float det = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
    if (SDL_fabsf(det) < .001f) return;
    const int left = (int)SDL_clamp(SDL_min(a.x, SDL_min(b.x, c.x)), 0, STILL_W);
    const int right = (int)SDL_clamp(SDL_max(a.x, SDL_max(b.x, c.x)), 0, STILL_W - 1);
    const int top = (int)SDL_clamp(SDL_min(a.y, SDL_min(b.y, c.y)), 0, STILL_H);
    const int bottom = (int)SDL_clamp(SDL_max(a.y, SDL_max(b.y, c.y)), 0, STILL_H - 1);
    for (int y = top; y <= bottom; ++y) for (int x = left; x <= right; ++x) {
        float dx = (float)x + .5f - c.x, dy = (float)y + .5f - c.y;
        float i = ((b.y - c.y) * dx + (c.x - b.x) * dy) / det;
        float j = ((c.y - a.y) * dx + (a.x - c.x) * dy) / det;
        float k = 1 - i - j;
        if (i < 0 || j < 0 || k < 0) continue;
        uint32_t texel = UINT32_MAX;
        if (face->texture != SCENE_PLAIN) {
            float z = 1 / (a.depth * i + b.depth * j + c.depth * k);
            int u = (int)SDL_clamp((a.u * i + b.u * j + c.u * k) * z, face->left, face->right);
            int v = (int)SDL_clamp((a.v * i + b.v * j + c.v * k) * z, face->top, face->bottom);
            if ((unsigned)u >= QUEUE_SIDE || (unsigned)v >= q->rows) continue;
            texel = q->pixels[v * QUEUE_SIDE + u];
        }
        s->pixels[y][x] = blend(s->pixels[y][x], texel, face->corner[0].tint, face->light != 0);
    }
}

Still *preview_take(const QueueView *q)
{
    if (!q || !q->count) return NULL;
    Still *s = SDL_calloc(1, sizeof *s);
    if (!s) return NULL;
    float unit = SDL_max(STILL_W / (2 * q->half_width), STILL_H / 240.f) * q->focal;
    for (unsigned i = 0; i < q->count; ++i) {
        const SceneQuad *f = q->quads + i;
        Point2 p[4];
        bool visible = true;
        for (int j = 0; j < 4; ++j) {
            if (!(f->corner[j].z > 0)) { visible = false; break; }
            p[j] = project(f->corner[j], unit);
        }
        if (!visible) continue;
        triangle(s, q, f, p[1], p[0], p[3]);
        triangle(s, q, f, p[1], p[3], p[2]);
    }
    return s;
}

/* Fixed size, little-endian RGB565. No image decoder or file-supplied
 * dimensions. Missing previews never prevent playback. */
enum { BYTES = 4 + STILL_W * STILL_H * 2 };

void preview_save(const char *path, const Still *still)
{
    if (!still) return;
    uint8_t *data = SDL_malloc(BYTES);
    if (!data) return;
    SDL_memcpy(data, "AZT1", 4);
    for (int y = 0, i = 4; y < STILL_H; ++y) for (int x = 0; x < STILL_W; ++x) {
        uint32_t p = still->pixels[y][x];
        uint32_t rgb = (p & 248) << 8 | (p >> 5 & 2016) | (p >> 19 & 31);
        data[i++] = (uint8_t)rgb;
        data[i++] = (uint8_t)(rgb >> 8);
    }
    char *file = join_path(path, ".preview");
    if (file) replace_file(file, data, BYTES);
    SDL_free(file);
    SDL_free(data);
}

static Still *read_preview(const char *file)
{
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(file, &info) || info.type != SDL_PATHTYPE_FILE || info.size != BYTES) return NULL;
    SDL_IOStream *stream = SDL_IOFromFile(file, "rb");
    if (!stream) return NULL;
    uint8_t *data = SDL_malloc(BYTES);
    Still *s = NULL;
    if (data && SDL_ReadIO(stream, data, BYTES) == BYTES && !SDL_memcmp(data, "AZT1", 4))
        s = SDL_malloc(sizeof *s);
    SDL_CloseIO(stream);
    if (s) for (int y = 0, i = 4; y < STILL_H; ++y) for (int x = 0; x < STILL_W; ++x, i += 2) {
        unsigned p = data[i] | (unsigned)data[i + 1] << 8;
        s->pixels[y][x] = 0xff000000 | (p >> 8 & 248) | (p & 2016) << 5 | (p & 31) << 19;
    }
    SDL_free(data);
    return s;
}

Still *preview_read(const char *path)
{
    char *file = join_path(path, ".preview");
    Still *s = file ? read_preview(file) : NULL;
    SDL_free(file);
    return s;
}

void preview_remove(const char *path)
{
    char *file = join_path(path, ".preview");
    Still *s = file ? read_preview(file) : NULL;
    if (s) SDL_RemovePath(file);
    SDL_free(s);
    SDL_free(file);
}
