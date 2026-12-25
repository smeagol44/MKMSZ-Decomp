#include "extract.h"
#include "donor.h"
#include "poses.h"
#include <byward/wess.h>
#include <inttypes.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const uint8_t *donor;
    const TemplateFile *files; /* his first */
    unsigned fighter;          /* the donor's number for him */
    char root[1100];
    char *error;
    bool bad;
} Job;

static bool fail(Job *j, const char *format, ...)
{
    if (!j->bad) {
        va_list list;
        va_start(list, format);
        vsnprintf(j->error, SOUL_REASON, format, list);
        va_end(list);
    }
    j->bad = true;
    return false;
}

/* ---- Templates ------------------------------------------------------------ */

static const TemplateFile *files_of(unsigned index)
{
    static const char *const first[] = {"sektor", "reptile", "rayden", "cyber-smoke"};
    enum { KNOWN = sizeof first / sizeof *first };
    unsigned others = KNOWN;
    for (const TemplateFile *f = template_files; f->name; ++f) {
        if (f != template_files && !strcmp(f->fighter, f[-1].fighter)) continue;
        unsigned place = 0;
        while (place < KNOWN && strcmp(first[place], f->fighter)) ++place;
        if ((place < KNOWN ? place : others++) == index) return f;
    }
    return NULL;
}

static const TemplateFile *file_of(const TemplateFile *files, const char *name)
{
    for (const TemplateFile *f = files; f->name && !strcmp(f->fighter, files->fighter); ++f)
        if (!strcmp(f->name, name)) return f;
    return NULL;
}

const char *extract_id(unsigned index)
{
    const TemplateFile *f = files_of(index);
    return f ? f->fighter : NULL;
}

const char *extract_name(unsigned index)
{
    static char names[TEMPLATES_MOST][SOUL_ID];
    const TemplateFile *f = files_of(index), *manifest = f ? file_of(f, SOUL_MANIFEST) : NULL;
    if (!manifest || index >= TEMPLATES_MOST) return NULL;
    if (!*names[index]) {
        JsonFile json = json_read((const char *)manifest->data, manifest->size);
        snprintf(names[index], SOUL_ID, "%s", json_text(json.root, "name", f->fighter));
        json_free(&json);
    }
    return names[index];
}

/* ---- Reading import.json -------------------------------------------------- */

static uint32_t place(const Json *object, const char *key)
{
    const char *text = json_text(object, key, "0");
    return (uint32_t)strtoul(text, NULL, 16);
}

static int number(const Json *object, const char *key, int other)
{
    const Json *n = json_get(object, key);
    return n ? (int)n->number : other;
}

static int nth(const Json *list, unsigned i)
{
    const Json *n = json_at(list, i);
    return n ? (int)n->number : 0;
}

static void save(Job *j, const char *name, void *data, size_t size)
{
    char path[1300];
    snprintf(path, sizeof path, "%s/%s", j->root, name);
    if (!data || !soul_save(path, data, size)) fail(j, "%s can't be written.", path);
}

static void wide(uint16_t color, uint8_t out[4])
{
    for (int k = 0; k < 3; ++k) {
        const int c = color >> 5 * k & 31;
        out[k] = (uint8_t)(c << 3 | c >> 2);
    }
    out[3] = 255;
}

/* ---- Pictures ------------------------------------------------------------- */

static DonorPicture picture_of(const Job *j, const Json *row)
{
    static const struct {
        const char *key;
        ArtKind kind;
    } kinds[] = {{"frame", ART_FRAME}, {"part", ART_PART}, {"shared", ART_SHARED}};
    for (int i = 0; i < 3; ++i)
        if (json_get(row, kinds[i].key)) return donor_picture(j->donor, j->fighter, kinds[i].kind, place(row, kinds[i].key), place(row, "pairs"));
    return (DonorPicture){0};
}

static bool recolor(DonorPicture *p, const Json *map)
{
    const size_t size = (size_t)p->stride * (size_t)p->rows;
    for (size_t i = 0; p->pixels && i < size; ++i) {
        const Json *to = json_at(map, p->pixels[i]);
        if (!to) return false;
        p->pixels[i] = (uint8_t)to->number;
    }
    return p->pixels != NULL;
}

/* Without the blank columns that make up a whole block. */
static void save_picture(Job *j, const char *folder, const char *name, const DonorPicture *p, int colors, uint8_t palette[][4])
{
    SoulPicture out = {.width = p->width, .height = p->height, .colors = colors, .pixels = malloc((size_t)p->width * (size_t)p->height)};
    char path[200];
    size_t size = 0;
    snprintf(path, sizeof path, "%s/%s.png", folder, name);
    for (int y = 0; out.pixels && y < p->height; ++y) memcpy(out.pixels + y * p->width, p->pixels + y * p->stride, (size_t)p->width);
    memcpy(out.palette, palette, (size_t)colors * 4);
    uint8_t *data = out.pixels ? soul_png_write(&out, &size) : NULL;
    save(j, path, data, size);
    free(data);
    free(out.pixels);
}

typedef struct {
    char *text;
    size_t size, room;
} Text;

static void add(Text *t, const char *format, ...)
{
    va_list list;
    va_start(list, format);
    const int n = vsnprintf(t->text ? t->text + t->size : NULL, t->text ? t->room - t->size : 0, format, list);
    va_end(list);
    if (n > 0 && t->text && t->size + (size_t)n < t->room) t->size += (size_t)n;
}

enum { COLORS_MOST = 32 };
static int palette_from(const Job *j, const Json *palettes, const char *name, uint8_t out[COLORS_MOST][4])
{
    const Json *row = name ? json_get(palettes, name) : NULL;
    const uint32_t from = place(row, "from");
    const unsigned count = row ? donor_colors(j->donor, from) : 0;
    memset(out, 0, COLORS_MOST * 4);
    for (unsigned i = 1; i < count && i < COLORS_MOST; ++i) wide(donor_color(j->donor, from, i), out[i]);
    return count > COLORS_MOST ? COLORS_MOST : (int)count;
}

static void sprites(Job *j, const Json *import, Text *origins)
{
    const Json *maps = json_get(import, "maps"), *list = json_get(import, "sprites");
    const Json *palettes = json_get(import, "palettes"), *own = json_get(json_get(palettes, "body"), "colors");
    uint8_t palette[COLORS_MOST][4] = {{0}};
    const int colors = own ? (int)own->count + 1 : palette_from(j, palettes, "body", palette);
    if (colors < 2 || colors > COLORS_MOST) fail(j, "The template has no colors.");
    for (int i = 1; own && i < colors && !j->bad; ++i) {
        const Json *c = json_at(own, (unsigned)i - 1);
        const int32_t rgb = c && c->text ? soul_color(c->text) : -1;
        if (rgb < 0) fail(j, "The template has no colors.");
        for (int k = 0; k < 3; ++k) palette[i][k] = (uint8_t)(rgb >> (16 - 8 * k));
        palette[i][3] = 255;
    }
    add(origins, "{\n  \"sprites\": {");
    for (const Json *row = list ? list->first : NULL; row && !j->bad; row = row->next) {
        DonorPicture p = donor_picture(j->donor, j->fighter, ART_FRAME, place(row, "frame"), 0);
        /* A map is for a picture that the donor draws with another palette. */
        bool good = p.pixels && (!json_get(row, "map") || recolor(&p, json_at(maps, (unsigned)number(row, "map", 0))));
        if (good && json_get(row, "over")) {
            DonorPicture over = donor_picture(j->donor, j->fighter, ART_FRAME, place(row, "over"), 0);
            good = recolor(&over, json_at(maps, (unsigned)number(row, "over_map", 0)));
            p = picture_over(p, over);
        }
        if (good && p.pixels) save_picture(j, "sprites", row->key, &p, colors, palette);
        else fail(j, "The picture %s is damaged.", row->key);
        add(origins, "%s\n    \"%s\": [%d, %d]", row == list->first ? "" : ",", row->key, p.x + number(row, "shift", 0), p.y - number(row, "lower", 0));
        free(p.pixels);
    }
    add(origins, "\n  },\n");
}

/* Which palette a picture is drawn with: the one of the art or the effect
 * that shows it. */
static const char *palette_of(const Json *art, const Json *effects, const char *picture)
{
    static const char *const lists[] = {"flight", "held", "tension", "directions", "impact", "away"};
    for (const Json *a = art->first; a; a = a->next)
        for (int i = 0; i < 6; ++i) {
            const Json *list = json_get(a, lists[i]);
            for (const Json *row = list ? list->first : NULL; row; row = row->next)
                for (const Json *one = i == 3 ? row->first : row; one; one = i == 3 ? one->next : NULL) {
                    const char *name = one->kind == JSON_TEXT ? one->text : one->first ? one->first->text : NULL;
                    if (name && !strcmp(name, picture)) return json_text(a, i == 4 ? "impact_palette" : "palette", NULL);
                }
        }
    for (const Json *e = effects->first; e; e = e->next)
        for (const Json *f = json_get(e, "frames") ? json_get(e, "frames")->first : NULL; f; f = f->next)
            if (!strcmp(f->text, picture)) return json_text(e, "palette", NULL);
    return NULL;
}

static void art(Job *j, const Json *import, const Json *arts, const Json *effects, Text *origins)
{
    const Json *list = json_get(import, "art"), *palettes = json_get(import, "palettes");
    add(origins, "  \"art\": {");
    for (const Json *row = list ? list->first : NULL; row && !j->bad; row = row->next) {
        DonorPicture p = picture_of(j, row);
        uint8_t palette[COLORS_MOST][4];
        const int colors = palette_from(j, palettes, palette_of(arts, effects, row->key), palette);
        const Json *origin = json_get(row, "origin");
        if (!p.pixels || !colors) fail(j, "The picture %s is damaged.", row->key);
        for (int y = 0; p.pixels && json_get(row, "mirror") && y < p.rows; ++y)
            for (int x = 0; x < p.width / 2; ++x) {
                uint8_t *line = p.pixels + y * p.stride, swap = line[x];
                line[x] = line[p.width - 1 - x];
                line[p.width - 1 - x] = swap;
            }
        if (p.pixels && colors) save_picture(j, "art", row->key, &p, colors, palette);
        add(origins, "%s\n    \"%s\": [%d, %d]", row == list->first ? "" : ",", row->key, origin ? nth(origin, 0) : p.x, origin ? nth(origin, 1) : p.y);
        free(p.pixels);
    }
    add(origins, "\n  }\n}\n");
}

static void save_palettes(Job *j, const Json *import, Text *out)
{
    const Json *list = json_get(import, "palettes");
    add(out, "{");
    for (const Json *row = list ? list->first : NULL; row; row = row->next) {
        const Json *own = json_get(row, "colors");
        uint8_t palette[COLORS_MOST][4];
        const int count = own ? (int)own->count + 1 : palette_from(j, list, row->key, palette);
        add(out, "%s\n  \"%s\": [", row == list->first ? "" : ",", row->key);
        for (int i = 1; i < count; ++i) {
            add(out, "%s%s", i == 1 ? "" : ",", i % 10 == 1 ? "\n    " : " ");
            if (own) add(out, "\"%s\"", json_at(own, (unsigned)i - 1)->text);
            else add(out, "\"#%02x%02x%02x\"", palette[i][0], palette[i][1], palette[i][2]);
        }
        add(out, "\n  ]");
    }
    add(out, "\n}\n");
    save(j, "palettes.json", out->text, out->size);
}

/* ---- Icons of the powers --------------------------------------------------- */

enum { SIDE = 28 };
typedef struct {
    int c[3];
} Color;

static Color hex(const Json *object, const char *key)
{
    const int32_t c = soul_color(json_text(object, key, "#000000"));
    return (Color){{c >> 16 & 255, c >> 8 & 255, c & 255}};
}

static void average(const Color *from, int width, const int crop[3], Color *out)
{
    const int size = crop[2];
    for (int y = 0; y < SIDE; ++y)
        for (int x = 0; x < SIDE; ++x) {
            int sum[3] = {0}, n = 0;
            for (int v = crop[1] + y * size / SIDE; v < crop[1] + (y + 1) * size / SIDE; ++v)
                for (int u = crop[0] + x * size / SIDE; u < crop[0] + (x + 1) * size / SIDE; ++u, ++n)
                    for (int k = 0; k < 3; ++k) sum[k] += from[v * width + u].c[k];
            for (int k = 0; n && k < 3; ++k) out[y * SIDE + x].c[k] = sum[k] / n;
        }
}

/* His own pictures on a glow, in the size of the game's icons. */
static void icon(Job *j, const Json *plan)
{
    const Json *size = json_get(plan, "size"), *glow = json_get(plan, "glow"), *layers = json_get(plan, "layers");
    const int width = nth(size, 0), height = nth(size, 1), crop[3] = {nth(json_get(plan, "crop"), 0), nth(json_get(plan, "crop"), 1), nth(json_get(plan, "crop"), 2)};
    const Color inner = hex(glow, "inner"), outer = hex(glow, "outer"), white = {{255, 255, 255}};
    const Json *at = json_get(glow, "at"), *radius = json_get(glow, "radius");
    Color out[SIDE * SIDE] = {0};
    if (width <= 0 || height <= 0 || width > 512 || height > 512 || !at || at->count != 2 || !radius || radius->number <= 0 || crop[0] < 0 ||
        crop[1] < 0 || crop[2] < SIDE || crop[0] + crop[2] > width || crop[1] + crop[2] > height) {
        fail(j, "The template has a bad icon.");
        return;
    }
    Color *canvas = malloc((size_t)(width * height) * sizeof *canvas), *cover = calloc((size_t)(width * height), sizeof *cover);
    if (!canvas || !cover) fail(j, "no memory");
    for (int y = 0; !j->bad && y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const double dx = x - at->first->number, dy = y - at->first->next->number, far = sqrt(dx * dx + dy * dy) / radius->number, t = far < 1 ? far : 1;
            for (int k = 0; k < 3; ++k) canvas[y * width + x].c[k] = (int)(inner.c[k] + (outer.c[k] - inner.c[k]) * t);
        }
    for (const Json *l = layers ? layers->first : NULL; l && !j->bad; l = l->next) {
        DonorPicture p = picture_of(j, l);
        const Json *shade = json_get(l, "shade");
        const int skip = number(l, "skip", 0), left = nth(json_get(l, "at"), 0), top = nth(json_get(l, "at"), 1);
        const bool mirror = json_get(l, "mirror"), outlined = json_get(l, "outline");
        const uint32_t palette = place(l, "palette");
        if (!p.pixels) fail(j, "An icon's picture is damaged.");
        for (int y = 0; p.pixels && y < p.rows; ++y)
            for (int x = 0; x < p.width; ++x) {
                const uint8_t pixel = p.pixels[y * p.stride + (mirror ? p.width - 1 - x : x)];
                const int u = left + x, v = top + y;
                if (!pixel || pixel == skip || u < 0 || u >= width || v < 0 || v >= height) continue;
                const uint16_t c = donor_color(j->donor, palette, pixel);
                for (int k = 0; k < 3; ++k) canvas[v * width + u].c[k] = (int)((c >> 5 * k & 31) * 255 / 31 * (shade ? shade->number : 1.));
                if (outlined) cover[v * width + u] = white;
            }
        free(p.pixels);
    }
    if (!j->bad) average(canvas, width, crop, out);
    if (!j->bad && json_get(plan, "outline")) {
        const Color line = hex(plan, "outline");
        Color inside[SIDE * SIDE] = {0};
        average(cover, width, crop, inside);
        for (int i = 0; i < SIDE * SIDE; ++i) {
            const int x = i % SIDE, y = i / SIDE;
            if (inside[i].c[0] >= 96) continue;
            if ((x > 0 && inside[i - 1].c[0] >= 96) || (x < SIDE - 1 && inside[i + 1].c[0] >= 96) ||
                (y > 0 && inside[i - SIDE].c[0] >= 96) || (y < SIDE - 1 && inside[i + SIDE].c[0] >= 96))
                out[i] = line;
        }
    }
    free(canvas);
    free(cover);
    uint8_t pixels[SIDE * SIDE][4];
    for (int i = 0; i < SIDE * SIDE; ++i) {
        for (int k = 0; k < 3; ++k) pixels[i][k] = (uint8_t)out[i].c[k];
        pixels[i][3] = 255;
    }
    const SoulPicture picture = {.width = SIDE, .height = SIDE, .pixels = pixels[0]};
    char path[100];
    size_t bytes = 0;
    snprintf(path, sizeof path, "icons/%s.png", plan->key);
    uint8_t *data = j->bad ? NULL : soul_png_write(&picture, &bytes);
    save(j, path, data, bytes);
    free(data);
}

/* ---- Sounds ---------------------------------------------------------------- */

enum { WAVES = 0x2828, BOOKS = 0x4f48, SAMPLES = 0xab4370, WAVE_SIZE = 24, BOOK_SIZE = 264, BANK_RATE = 22050 };

static uint32_t big(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void sound(Job *j, const uint8_t *bank, size_t size, const char *name, unsigned number)
{
    if (BOOKS + BOOK_SIZE * (number + 1) > size) {
        fail(j, "The sound %s is damaged.", name);
        return;
    }
    const uint8_t *record = bank + WAVES + WAVE_SIZE * number, *notes = bank + BOOKS + BOOK_SIZE * number;
    WessBook book = {.order = (int32_t)big(notes), .predictors = (int32_t)big(notes + 4)};
    WessWave wave = {.offset = 0, .length = big(record + 4), .tuning_cents = (int32_t)big(record + 12), .loop = -1};
    const uint32_t from = big(record);
    int16_t *pcm = NULL;
    for (int i = 0; i < 128; ++i) book.coef[i] = (int16_t)(notes[8 + 2 * i] << 8 | notes[9 + 2 * i]);
    const bool there = from < DONOR_SIZE - SAMPLES && wave.length <= DONOR_SIZE - SAMPLES - from && book.order == 2 && book.predictors >= 1 && book.predictors <= 8;
    const WessBank one = {.wave_count = 1, .book_count = 1, .waves = &wave, .books = &book, .samples = j->donor + SAMPLES + from, .sample_size = wave.length};
    const int count = there ? wess_decode_wave(&one, 0, &pcm) : -1;
    const SoulSound out = {.rate = (int)lround(BANK_RATE * pow(2, wave.tuning_cents / 1200.)), .count = count, .samples = pcm, .loop = -1};
    char path[100];
    size_t bytes = 0;
    snprintf(path, sizeof path, "sounds/%s.wav", name);
    uint8_t *data = count > 0 ? soul_wav_write(&out, &bytes) : NULL;
    if (count <= 0) fail(j, "The sound %s is damaged.", name);
    save(j, path, data, bytes);
    free(data);
    free(pcm);
}

static void sounds(Job *j, const Json *list)
{
    size_t size = 0;
    uint8_t *bank = donor_sound_bank(j->donor, &size);
    if (!bank) fail(j, "The sounds are damaged.");
    for (const Json *row = list ? list->first : NULL; row && !j->bad; row = row->next) sound(j, bank, size, row->key, (unsigned)row->number);
    free(bank);
}

/* ---- All of it ------------------------------------------------------------- */

static JsonFile template_json(Job *j, const char *name)
{
    const TemplateFile *f = file_of(j->files, name);
    JsonFile out = f ? json_read((const char *)f->data, f->size) : (JsonFile){0};
    if (!out.root) fail(j, "The template of %s lacks %s.", j->files->fighter, name);
    return out;
}

int extract_find(const char *id)
{
    for (unsigned i = 0; extract_id(i); ++i)
        if (!strcmp(extract_id(i), id)) return (int)i;
    return -1;
}

int extract_revision(unsigned index)
{
    const TemplateFile *files = files_of(index), *manifest = files ? file_of(files, SOUL_MANIFEST) : NULL;
    JsonFile file = manifest ? json_read((const char *)manifest->data, manifest->size) : (JsonFile){0};
    const int revision = file.root ? (int)number(file.root, "revision", 1) : 1;
    json_free(&file);
    return revision;
}

static void record(Job *j)
{
    SoulPackage package;
    if (j->bad || !soul_open(&package, j->root, j->error)) {
        j->bad = true;
        return;
    }
    const uint64_t digest = soul_digest(&package, EXTRACT_RECORD);
    soul_close(&package);
    char text[96];
    const int size = snprintf(text, sizeof text, "{\"from\": \"mkt\", \"digest\": \"%016" PRIx64 "\"}\n", digest);
    if (digest) save(j, EXTRACT_RECORD, text, (size_t)size);
    else fail(j, "The new package can't be read.");
}

bool extract_aside(const uint8_t *donor, unsigned index, const char *folder, char made[EXTRACT_PATH], char error[SOUL_REASON])
{
    static const char *const folders[] = {"", "/moves", "/sprites", "/art", "/icons", "/sounds"};
    enum { TEXT = 1 << 17 };
    Job job = {.donor = donor, .files = files_of(index), .error = error}, *j = &job;
    char path[EXTRACT_PATH];
    *error = 0;
    if (!j->files) return fail(j, "There is no such fighter.");
    /* A point in front hides it from soul_scan. */
    snprintf(j->root, sizeof j->root, "%.1000s/.%s-new", folder, j->files->fighter);
    soul_remove(j->root);
    for (int i = 0; i < 6; ++i) {
        snprintf(path, sizeof path, "%s%s", j->root, folders[i]);
        if (!soul_folder(path)) return fail(j, "%s can't be written.", path);
    }
    /* The manifest first: only a folder with one is ever removed. */
    const TemplateFile *manifest = file_of(j->files, SOUL_MANIFEST);
    if (manifest) save(j, manifest->name, (void *)(uintptr_t)manifest->data, manifest->size);
    for (const TemplateFile *f = j->files; f->name && !strcmp(f->fighter, j->files->fighter); ++f)
        if (f != manifest && strcmp(f->name, "import.json")) save(j, f->name, (void *)(uintptr_t)f->data, f->size);
    JsonFile import = template_json(j, "import.json"), arts = template_json(j, "art.json"), effects = template_json(j, "effects.json");
    Text origins = {malloc(TEXT), 0, TEXT}, palettes = {malloc(TEXT), 0, TEXT};
    if (!origins.text || !palettes.text) fail(j, "no memory");
    if (!j->bad) {
        const Json *icons = json_get(import.root, "icons");
        j->fighter = (unsigned)number(import.root, "fighter", 0);
        sprites(j, import.root, &origins);
        art(j, import.root, arts.root, effects.root, &origins);
        save(j, "origins.json", origins.text, origins.size);
        save_palettes(j, import.root, &palettes);
        for (const Json *plan = icons ? icons->first : NULL; plan && !j->bad; plan = plan->next) icon(j, plan);
        sounds(j, json_get(import.root, "sounds"));
    }
    free(origins.text);
    free(palettes.text);
    json_free(&import);
    json_free(&arts);
    json_free(&effects);
    if (!j->bad) j->bad = !poses_make(j->root, error);
    record(j);
    if (j->bad) soul_remove(j->root);
    else snprintf(made, EXTRACT_PATH, "%s", j->root);
    return !j->bad;
}

bool extract_character(const uint8_t *donor, unsigned index, const char *folder, char error[SOUL_REASON])
{
    char made[EXTRACT_PATH], last[EXTRACT_PATH];
    if (!extract_aside(donor, index, folder, made, error)) return false;
    snprintf(last, sizeof last, "%s/%s", folder, extract_id(index));
    soul_remove(last);
    if (soul_rename(made, last)) return true;
    soul_remove(made);
    snprintf(error, SOUL_REASON, "%.150s can't be written.", last);
    return false;
}
