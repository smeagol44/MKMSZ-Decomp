#include "starter.h"
#include "extract.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- The figure ------------------------------------------------------------- */

/* Angles in degrees: 0 hangs down, 90 points forward. The figure stands on
 * the ground with its lowest part, or its hip is `up` above the ground. */
typedef struct {
    const char *name;
    int lean, up; /* of the back, forward; up: 0 for on the ground */
    int arm[2][2], leg[2][2]; /* front and back; upper and lower part */
} Pose;
static const Pose poses[] = {
    {"stance-1", 8, 0, {{35, 115}, {15, 95}}, {{28, 8}, {-22, -30}}},
    {"stance-2", 10, 0, {{37, 118}, {17, 98}}, {{31, 6}, {-24, -34}}},
    {"stance-3", 12, 0, {{39, 121}, {19, 101}}, {{34, 4}, {-26, -38}}},
    {"walk-1", 6, 0, {{-15, 40}, {30, 85}}, {{26, 18}, {-20, -34}}},
    {"walk-2", 6, 0, {{5, 60}, {15, 70}}, {{8, 2}, {-2, -42}}},
    {"walk-3", 6, 0, {{30, 85}, {-15, 40}}, {{-20, -34}, {26, 18}}},
    {"walk-4", 6, 0, {{15, 70}, {5, 60}}, {{-2, -42}, {8, 2}}},
    {"run-1", 22, 0, {{-50, 30}, {50, 130}}, {{62, 10}, {-30, -80}}},
    {"run-2", 22, 0, {{-10, 60}, {15, 95}}, {{25, 0}, {5, -80}}},
    {"run-3", 22, 0, {{50, 130}, {-50, 30}}, {{-30, -80}, {62, 10}}},
    {"run-4", 22, 0, {{15, 95}, {-10, 60}}, {{5, -80}, {25, 0}}},
    {"turn", 0, 0, {{10, 60}, {-10, 40}}, {{8, 0}, {-8, -8}}},
    {"duck-1", 22, 0, {{40, 110}, {20, 90}}, {{65, -20}, {10, -60}}},
    {"duck-2", 30, 0, {{45, 120}, {30, 100}}, {{100, -28}, {55, -88}}},
    {"duck-block", 25, 0, {{70, 160}, {55, 150}}, {{100, -28}, {55, -88}}},
    {"duck-punch", 35, 0, {{88, 92}, {-20, 60}}, {{100, -28}, {55, -88}}},
    {"duck-kick", -30, 0, {{-30, -20}, {-50, -40}}, {{88, 84}, {60, -100}}},
    {"block", 2, 0, {{60, 160}, {45, 150}}, {{24, 6}, {-20, -28}}},
    {"punch-ready", -4, 0, {{-40, 80}, {40, 120}}, {{30, 8}, {-28, -34}}},
    {"high-punch", 16, 0, {{98, 102}, {-30, 50}}, {{38, 4}, {-38, -38}}},
    {"low-punch", 18, 0, {{74, 82}, {-30, 50}}, {{38, 4}, {-38, -38}}},
    {"uppercut", -6, 0, {{160, 178}, {-30, 20}}, {{18, 4}, {-16, -20}}},
    {"kick-ready", -10, 0, {{30, 100}, {10, 80}}, {{85, -10}, {-6, -6}}},
    {"high-kick", -32, 0, {{10, 70}, {-30, 20}}, {{124, 122}, {-6, 0}}},
    {"low-kick", -22, 0, {{20, 80}, {-20, 30}}, {{82, 80}, {-4, 0}}},
    {"jump", 14, 62, {{60, 130}, {40, 110}}, {{95, -20}, {60, -60}}},
    {"jump-kick", -18, 66, {{20, 70}, {-30, 10}}, {{88, 84}, {40, -90}}},
    {"flip-1", 60, 74, {{100, 200}, {90, 190}}, {{190, 40}, {175, 30}}},
    {"flip-2", 150, 74, {{190, 290}, {180, 280}}, {{280, 130}, {265, 120}}},
    {"flip-3", 240, 74, {{280, 380}, {270, 370}}, {{370, 220}, {355, 210}}},
    {"flip-4", 330, 74, {{370, 470}, {360, 460}}, {{460, 310}, {445, 300}}},
    {"hit", -24, 0, {{40, 60}, {-10, 20}}, {{22, 8}, {-12, -26}}},
    {"hit-low", 48, 0, {{50, 90}, {30, 70}}, {{20, -6}, {-14, -30}}},
    {"fall-1", -55, 40, {{60, 90}, {-70, -50}}, {{70, 50}, {40, 10}}},
    {"fall-2", -80, 20, {{100, 110}, {-90, -80}}, {{95, 80}, {70, 45}}},
    {"lying", -88, 0, {{-92, -88}, {-100, -84}}, {{88, 92}, {82, 96}}},
    {"cast", 10, 0, {{88, 90}, {80, 88}}, {{36, 4}, {-34, -38}}},
};
enum { SIDE = 240, PLACE_X = 120, PLACE_Y = 70, GROUND = PLACE_Y + 120, POSES = sizeof poses / sizeof *poses };
enum { SKIN = 1, SUIT = 4, SHADE = 8, BELT = 11, LINE = 13, BODY = 14 }; /* in palettes.json */

typedef struct {
    double x, y;
} Dot;
static Dot from(Dot a, double degrees, double length)
{
    const double r = degrees * 3.14159265358979 / 180;
    return (Dot){a.x + sin(r) * length, a.y + cos(r) * length};
}

/* A rounded limb with a dark edge, lit from above and in front. `shades`
 * colors follow `color`, from light to dark. */
static void limb(uint8_t *to, Dot a, Dot b, double ra, double rb, int color, int shades)
{
    const double dx = b.x - a.x, dy = b.y - a.y, length = dx * dx + dy * dy;
    for (int y = 0; y < SIDE; ++y)
        for (int x = 0; x < SIDE; ++x) {
            double t = length > 0 ? ((x - a.x) * dx + (y - a.y) * dy) / length : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const double ox = x - a.x - t * dx, oy = y - a.y - t * dy, r = ra + (rb - ra) * t, d = sqrt(ox * ox + oy * oy);
            if (d > r) continue;
            const double light = (ox * .5 - oy * .8) / r; /* -1 to 1 */
            int shade = (int)((1 - light) / 2 * shades);
            shade = shade < 0 ? 0 : shade >= shades ? shades - 1 : shade;
            to[y * SIDE + x] = (uint8_t)(d > r - 1.1 ? LINE : color + shade);
        }
}

static void figure(uint8_t *to, const Pose *p, double hip)
{
    enum { BACK = 34, ARM = 17, THIGH = 26, SHIN = 27 };
    const Dot h = {PLACE_X, hip}, neck = from(h, 180 - p->lean, BACK), head = from(neck, 180 - p->lean * .6, 13);
    for (int i = 1; i >= 0; --i) {
        const int suit = i ? SHADE : SUIT, shades = i ? 3 : 4;
        const Dot shoulder = from(neck, 180 - p->lean, -4), elbow = from(shoulder, p->arm[i][0], ARM), hand = from(elbow, p->arm[i][1], ARM);
        const Dot knee = from(h, p->leg[i][0], THIGH), foot = from(knee, p->leg[i][1], SHIN), toe = from(foot, p->leg[i][1] + 80, 8);
        if (i) limb(to, shoulder, elbow, 5, 4.5, suit, shades);
        if (i) limb(to, elbow, hand, 4.5, 4, SKIN + 1, 2);
        limb(to, foot, toe, 4, 3, suit, shades);
        limb(to, knee, foot, 6, 4, suit, shades);
        limb(to, h, knee, 8, 6, suit, shades);
        if (i) continue;
        limb(to, h, neck, 8, 11, suit, shades);
        limb(to, from(h, 180 - p->lean + 90, 6), from(h, 180 - p->lean - 90, 6), 3.5, 3.5, BELT, 2);
        limb(to, neck, head, 4, 4, SKIN + 1, 2);
        limb(to, head, from(head, 180 - p->lean * .6, 4), 7.5, 7.5, SKIN, 3);
        limb(to, from(head, 180 - p->lean * .6, 6), from(head, 100 - p->lean * .6, 5), 4.5, 3, suit, shades);
        limb(to, shoulder, elbow, 5.5, 5, suit, shades);
        limb(to, elbow, hand, 5, 4.5, SKIN, 3);
    }
}

static int lowest(const uint8_t *canvas)
{
    for (int i = SIDE * SIDE; i-- > 0;)
        if (canvas[i]) return i / SIDE;
    return 0;
}

/* ---- Files -------------------------------------------------------------------- */

typedef struct {
    char root[1100], *error;
    uint8_t color[16][4];
    char origins[8192];
    size_t size;
    bool bad;
} Work;

static void fail(Work *w, const char *what)
{
    if (!w->bad) snprintf(w->error, SOUL_REASON, "%.150s can't be written.", what);
    w->bad = true;
}

static void save(Work *w, const char *name, const void *data, size_t size)
{
    char path[1200];
    snprintf(path, sizeof path, "%s/%s", w->root, name);
    if (!w->bad && (!data || !soul_save(path, data, size))) fail(w, name);
}

/* The part of the canvas that is drawn on, and where its place is there. */
static void cut(Work *w, const uint8_t *canvas, const char *folder, const char *name, int colors, int x, int y, bool first)
{
    int left = SIDE, right = 0, top = SIDE, bottom = 0;
    for (int i = 0; i < SIDE * SIDE; ++i) {
        if (!canvas[i]) continue;
        left = i % SIDE < left ? i % SIDE : left;
        right = i % SIDE > right ? i % SIDE : right;
        top = i / SIDE < top ? i / SIDE : top;
        bottom = i / SIDE;
    }
    SoulPicture p = {.width = right - left + 1, .height = bottom - top + 1, .colors = colors};
    uint8_t *data = NULL;
    char path[80];
    size_t size = 0;
    memcpy(p.palette, w->color, sizeof w->color);
    if (left <= right && (p.pixels = malloc((size_t)p.width * (size_t)p.height)) != NULL) {
        for (int i = 0; i < p.height; ++i) memcpy(p.pixels + i * p.width, canvas + (top + i) * SIDE + left, (size_t)p.width);
        data = soul_png_write(&p, &size);
    }
    snprintf(path, sizeof path, "%s/%s.png", folder, name);
    save(w, path, data, size);
    free(data);
    free(p.pixels);
    w->size += (size_t)snprintf(w->origins + w->size, sizeof w->origins - w->size, "%s\n    \"%s\": [%d, %d]", first ? "" : ",", name, x - left, y - top);
}

static const TemplateFile *file(const char *name)
{
    const TemplateFile *f = starter_files;
    while (f->name && strcmp(f->name, name)) ++f;
    return f->name ? f : NULL;
}

/* The colors as palettes.json has them, for the pictures. */
static void colors(Work *w, const char *name)
{
    const TemplateFile *f = file("palettes.json");
    JsonFile json = json_read((const char *)f->data, f->size);
    const Json *list = json_get(json.root, name);
    memset(w->color, 0, sizeof w->color);
    for (unsigned i = 0; list && i < list->count && i < 15; ++i) {
        const int32_t rgb = soul_color(json_at(list, i)->text);
        for (int k = 0; k < 3; ++k) w->color[i + 1][k] = (uint8_t)(rgb >> (16 - 8 * k));
        w->color[i + 1][3] = 255;
    }
    json_free(&json);
}

/* A glowing ball with rays, brightest in the middle. */
static void glow(uint8_t *canvas, double radius, double rays, double hole, double turn)
{
    enum { COLORS = 6 };
    memset(canvas, 0, SIDE * SIDE);
    for (int i = 0; i < SIDE * SIDE; ++i) {
        const double x = i % SIDE - PLACE_X, y = i / SIDE - PLACE_Y, d = sqrt(x * x + y * y);
        const double ray = fabs(cos(3 * (atan2(y, x) + turn))), edge = radius + rays * ray * ray * ray * ray;
        if (d < edge && d >= hole) canvas[i] = (uint8_t)(1 + (int)(d / edge * (COLORS - .01)));
    }
}

static void icon(Work *w, uint8_t *canvas, const char *name)
{
    enum { ICON = 28 };
    SoulPicture p = {ICON, ICON, 0, calloc(ICON * ICON, 4), {{0}}};
    size_t size = 0;
    for (int i = 0; p.pixels && i < ICON * ICON; ++i) {
        const int x = i % ICON, y = i / ICON;
        const uint8_t of = canvas[(PLACE_Y + 2 * y - ICON) * SIDE + PLACE_X + 2 * x - ICON];
        const uint8_t ground[4] = {(uint8_t)(16 + y), (uint8_t)(24 + 2 * y), (uint8_t)(48 + 3 * y), 255};
        memcpy(p.pixels + 4 * i, of ? w->color[of] : ground, 4);
    }
    uint8_t *data = p.pixels ? soul_png_write(&p, &size) : NULL;
    save(w, name, data, size);
    free(data);
    free(p.pixels);
}

/* A tone that slides from one pitch to another and fades, partly noise. */
static void tone(Work *w, const char *name, double seconds, double high, double low, double noise)
{
    enum { RATE = 16000 };
    const int count = (int)(seconds * RATE);
    SoulSound s = {RATE, count, malloc((size_t)count * 2), -1, 0};
    size_t size = 0;
    uint32_t random = 1;
    double angle = 0;
    for (int i = 0; s.samples && i < count; ++i) {
        const double t = (double)i / count;
        random = random * 1664525 + 1013904223;
        angle += (high + (low - high) * t) * 2 * 3.14159265358979 / RATE;
        s.samples[i] = (int16_t)(20000 * (1 - t) * (1 - t) * (sin(angle) * (1 - noise) + ((random >> 16) / 32768. - 1) * noise));
    }
    uint8_t *data = s.samples ? soul_wav_write(&s, &size) : NULL;
    save(w, name, data, size);
    free(data);
    free(s.samples);
}

static bool proper(const char *id)
{
    const size_t n = strlen(id);
    return n && n < SOUL_ID && strspn(id, "abcdefghijklmnopqrstuvwxyz0123456789-_") == n;
}

bool starter_write(const char *folder, const char *id, const char *name, char error[SOUL_REASON])
{
    static const char *const folders[] = {"", "/moves", "/sprites", "/art", "/icons", "/sounds"};
    Work work = {.error = error}, *w = &work;
    char path[1200], manifest[256];
    uint8_t *canvas = malloc(SIDE * SIDE);
    *error = 0;
    if (!proper(id) || !*name || strlen(name) >= SOUL_ID || strpbrk(name, "\"\\\n")) {
        snprintf(error, SOUL_REASON, "The id takes a to z, 0 to 9, - and _. The name takes up to %d letters.", SOUL_ID - 1);
        free(canvas);
        return false;
    }
    snprintf(w->root, sizeof w->root, "%.1000s/%s", folder, id);
    if (!canvas || soul_list(w->root, false, NULL, NULL)) {
        snprintf(error, SOUL_REASON, "%.150s is already there.", w->root);
        free(canvas);
        return false;
    }
    for (int i = 0; i < 6; ++i) {
        snprintf(path, sizeof path, "%.1099s%s", w->root, folders[i]);
        if (!soul_folder(path)) fail(w, path);
    }
    const int size = snprintf(manifest, sizeof manifest, "{\"soul\": %d, \"id\": \"%s\", \"name\": \"%s\", \"game\": \"mkmsz\", \"revision\": 1}\n", SOUL_FORMAT, id, name);
    save(w, SOUL_MANIFEST, manifest, (size_t)size);
    for (const TemplateFile *f = starter_files; f->name; ++f) save(w, f->name, f->data, f->size);

    colors(w, "body");
    w->size = (size_t)snprintf(w->origins, sizeof w->origins, "{\n  \"sprites\": {");
    for (int i = 0; i < POSES; ++i) {
        memset(canvas, 0, SIDE * SIDE);
        figure(canvas, &poses[i], poses[i].up ? GROUND - poses[i].up : PLACE_Y + 50);
        if (!poses[i].up) {
            const int down = GROUND - 1 - lowest(canvas);
            memset(canvas, 0, SIDE * SIDE);
            figure(canvas, &poses[i], PLACE_Y + 50 + down);
        }
        cut(w, canvas, "sprites", poses[i].name, BODY, PLACE_X, PLACE_Y, !i);
    }
    w->size += (size_t)snprintf(w->origins + w->size, sizeof w->origins - w->size, "\n  },\n  \"art\": {");
    colors(w, "spark");
    for (int i = 0; i < 7; ++i) {
        char of[16];
        snprintf(of, sizeof of, i < 3 ? "spark-%d" : "burst-%d", i < 3 ? i + 1 : i - 2);
        glow(canvas, i < 3 ? 6 : 6 + 5 * (i - 2), i < 3 ? 6 : 4 + 2 * i, i < 3 ? 0 : 6 * (i - 3), i * .35);
        cut(w, canvas, "art", of, 7, PLACE_X, PLACE_Y, !i);
    }
    w->size += (size_t)snprintf(w->origins + w->size, sizeof w->origins - w->size, "\n  }\n}\n");
    if (w->size >= sizeof w->origins) fail(w, "origins.json");
    else save(w, "origins.json", w->origins, w->size);
    glow(canvas, 12, 14, 0, 0);
    icon(w, canvas, "icons/spark.png");
    glow(canvas, 18, 8, 9, .5);
    icon(w, canvas, "icons/rush.png");
    tone(w, "sounds/spark.wav", .35, 1400, 300, .15);
    tone(w, "sounds/burst.wav", .5, 220, 60, .6);
    free(canvas);
    return !w->bad;
}
