#include "fighter.h"
#include "cartridge.h"
#include <byward/sha256.h>
#include <stdlib.h>
#include <string.h>

#include "fighters/sektor.inc"
#include "fighters/reptile.inc"
#include "fighters/rayden.inc"
#include "fighters/cyber_smoke.inc"

const Fighter *fighter_import(unsigned index)
{
    static const Fighter *const all[IMPORTS] = {&sektor, &reptile, &rayden, &cyber_smoke};
    return index < IMPORTS ? all[index] : NULL;
}

/* ---- What the recipe says ------------------------------------------------ */

/* His own place in the cartridge may hold anything; elsewhere the game's own
 * bytes have to be there still, or a plan and he want the same instruction. */
static bool untouched(const Image *image, const uint8_t *clean, uint32_t at, uint32_t size)
{
    if (at > ROM_SIZE || size > ROM_SIZE - at) return false;
    return (at >= FIGHTER_FILE_ROM && at + size <= FIGHTER_FILE_ROM + FIGHTER_FILE_SIZE) || !memcmp(image->data + at, clean + at, size);
}

static void copies(Image *image, const Fighter *f, const uint8_t *clean, const uint8_t *donor)
{
    size_t bank_size = 0, event_size = 0;
    unsigned event = 0;
    uint8_t *bank = donor_sound_bank(donor, &bank_size), *notes = NULL;
    for (size_t i = 0; i < f->copies_count; ++i) {
        const FighterCopy *c = &f->copies[i];
        const uint8_t *data = clean;
        size_t size = ROM_SIZE, from = c->from;
        if (c->kind == COPY_DONOR) {
            data = donor;
            size = DONOR_SIZE;
        } else if (c->kind == COPY_SOUNDS) {
            data = bank;
            size = bank_size;
        } else if (c->kind == COPY_TRACK) {
            if (!notes || event != c->from >> 16) {
                free(notes);
                notes = donor_event(donor, event = c->from >> 16, &event_size);
            }
            data = notes;
            size = event_size;
            from = c->from & 0xffff;
        }
        if (!data || from > size || c->size > size - from) image_fail(image, "The Trilogy image is damaged", c->to);
        else if (!untouched(image, clean, c->to, c->size)) image_fail(image, "The fighter and the plan collide", c->to);
        else memcpy(image->data + c->to, data + from, c->size);
    }
    free(notes);
    free(bank);
}

static void words(Image *image, const Fighter *f, const uint8_t *clean, bool check)
{
    for (const uint32_t *w = f->words; *w; w += 2 + w[1])
        for (uint32_t i = 0; i < w[1]; ++i) {
            const uint32_t at = w[0] + 4 * i;
            if (!check) image_put(image, at, w[2 + i]);
            else if (!untouched(image, clean, at, 4)) image_fail(image, "The fighter and the plan collide", at);
        }
}

/* ---- Pictures of moves --------------------------------------------------- */

/* The game's packing kind 4: single bytes and runs from the last 1024. */
static size_t pack(const uint8_t *in, size_t size, uint8_t *out, size_t room)
{
    enum { REACH = 1024, LONGEST = 65, NONE = -1 };
    uint8_t *tokens = malloc(size + 2), *control = calloc(size / 8 + 2, 1);
    int32_t *latest = malloc(65536 * sizeof *latest), *before = malloc((size + 1) * sizeof *before);
    size_t count = 0, token = 0, total = 0;
    const bool good = tokens && control && latest && before;
    if (good)
        for (int i = 0; i < 65536; ++i) latest[i] = NONE;
    for (size_t i = 0; good && i < size;) {
        size_t best = 0, from = 0;
        if (i + 2 <= size)
            for (int32_t s = latest[in[i] << 8 | in[i + 1]]; s != NONE && i - (size_t)s <= REACH; s = before[s]) {
                if (!((1 + s) & 1023)) continue; /* that place means the end */
                size_t length = 0;
                while (length < LONGEST && i + length < size && in[(size_t)s + length] == in[i + length]) ++length;
                if (length > best) {
                    best = length;
                    from = (size_t)s;
                    if (length == LONGEST) break;
                }
            }
        const size_t step = best >= 3 ? best : 1;
        if (step == 1) {
            control[count / 8] |= (uint8_t)(0x80 >> count % 8);
            tokens[token++] = in[i];
        } else {
            const size_t index = (1 + from) & 1023;
            tokens[token++] = (uint8_t)(index >> 2);
            tokens[token++] = (uint8_t)((index & 3) << 6 | (best - 2));
        }
        ++count;
        for (size_t k = i; k < i + step && k + 2 <= size; ++k) {
            int32_t *last = &latest[in[k] << 8 | in[k + 1]];
            before[k] = *last;
            *last = (int32_t)k;
        }
        i += step;
    }
    const size_t controls = (count + 1 + 7) / 8;
    if (good && 8 + controls + token + 2 <= room) {
        total = 8 + controls + token + 2;
        const size_t start = 4 + controls;
        const uint8_t head[8] = {(uint8_t)total, (uint8_t)(total >> 8), (uint8_t)(total >> 16), 4,
                                 (uint8_t)start, (uint8_t)(start >> 8), (uint8_t)(start >> 16), 0};
        memcpy(out, head, 8);
        memcpy(out + 8, control, controls);
        memcpy(out + 8 + controls, tokens, token);
        memset(out + total - 2, 0, 2);
    }
    free(tokens);
    free(control);
    free(latest);
    free(before);
    return total;
}

static void art(Image *image, const Fighter *f, const uint8_t *donor)
{
    for (size_t i = 0; i < f->art_count; ++i) {
        const FighterArt *a = &f->art[i];
        DonorPicture p = donor_picture(donor, f->donor, a->kind, a->from, a->pairs);
        const size_t size = p.pixels ? (size_t)p.stride * (size_t)p.rows : 0;
        for (int y = 0; size && a->mirror && y < p.rows; ++y)
            for (int x = 0; x < p.width / 2; ++x) {
                uint8_t *row = p.pixels + y * p.stride, swap = row[x];
                row[x] = row[p.width - 1 - x];
                row[p.width - 1 - x] = swap;
            }
        for (size_t k = 0; k < size; ++k)
            if (p.pixels[k]) p.pixels[k] = (uint8_t)(p.pixels[k] + a->shift);
        const size_t room = a->to < FIGHTER_FILE_ROM + FIGHTER_POSES_END ? FIGHTER_FILE_ROM + FIGHTER_POSES_END - a->to : 0;
        uint8_t *to = image->data + a->to;
        bool good = size && size + 4 <= room;
        if (good && a->packed) good = pack(p.pixels, size, to, room) != 0;
        else if (good) {
            memset(to, 0, 4);
            memcpy(to + 4, p.pixels, size);
        }
        free(p.pixels);
        if (!good) image_fail(image, "A picture of the Trilogy image is damaged", a->from);
    }
}

static void colors(Image *image, const Fighter *f, const uint8_t *donor)
{
    for (size_t i = 0; i < f->colors_count; ++i)
        for (uint32_t k = 0; k < f->colors[i].count; ++k) {
            const uint16_t color = donor_color(donor, f->colors[i].from, k + 1);
            image->data[f->colors[i].to + 2 * k] = (uint8_t)(color >> 8);
            image->data[f->colors[i].to + 2 * k + 1] = (uint8_t)color;
        }
}

/* ---- Help for the powers ------------------------------------------------- */

/* The game's texts for the nine powers are lists of lines, 1 between their
 * parts. His take the same room. One line belongs to the button names too. */
enum {
    HELP_TABLE = 0xa78a0, HELP_FIRST = 0xa7730, HELP_END = 0xa78a0, LINES_FIRST = 0xaf1d8, LINES_END = 0xaf514,
    KEPT = 0xaf204, KEPT_SIZE = 10, MOST_LINES = 96, LINE = 20
};
/* Resident code and data, from a place in the cartridge to its address. */
#define RESIDENT 0x7ffff400u
typedef struct {
    char text[LINE];
    uint32_t at;
} Line;
typedef struct {
    Line line[MOST_LINES];
    unsigned count;
    uint32_t next[2], record;
    uint8_t lines[LINES_END - LINES_FIRST], records[HELP_END - HELP_FIRST];
} Help;

static bool keep(Help *h, uint32_t word)
{
    if (h->record + 4 > sizeof h->records) return false;
    for (int i = 0; i < 4; ++i) h->records[h->record++] = (uint8_t)(word >> (24 - 8 * i));
    return true;
}

/* Where a line is, after adding it if it's new. */
static uint32_t line_at(Help *h, const char *text, size_t size)
{
    for (unsigned i = 0; i < h->count; ++i)
        if (!strncmp(h->line[i].text, text, size) && !h->line[i].text[size]) return h->line[i].at;
    const uint32_t end[2] = {KEPT, LINES_END};
    if (size >= LINE || h->count == MOST_LINES) return 0;
    for (int part = 0; part < 2; ++part)
        if (h->next[part] + size + 1 <= end[part]) {
            Line *l = &h->line[h->count++];
            memcpy(l->text, text, size);
            l->text[size] = 0;
            l->at = h->next[part];
            h->next[part] = (h->next[part] + (uint32_t)size + 4) & ~3u;
            memcpy(h->lines + (l->at - LINES_FIRST), text, size);
            return l->at;
        }
    return 0;
}

/* One power's text. "=6136": the game's own for power 6, with 1, 3 and 6
 * lines in its parts. Otherwise lines end with / and parts with |. The lines
 * of all powers come first in the reference's order, then the lists. */
static bool help_text(Help *h, const char *text, const uint8_t *clean, const Image *source, bool lists)
{
    if (*text == '=') {
        uint32_t at = image_word(source, HELP_TABLE + 4u * (uint32_t)(text[1] - '0')) - RESIDENT;
        for (const char *part = text + 2; *part; ++part) {
            if (lists && part > text + 2 && !keep(h, 1)) return false;
            for (int left = *part - '0'; left > 0; at += 4) {
                const uint32_t word = image_word(source, at);
                if (word < 2) continue;
                const uint32_t from = word - RESIDENT;
                if (from >= ROM_SIZE - LINE) return false;
                const uint8_t *end = memchr(clean + from, 0, LINE);
                const uint32_t line = end ? line_at(h, (const char *)clean + from, (size_t)(end - (clean + from))) : 0;
                if (!line || (lists && !keep(h, RESIDENT + line))) return false;
                --left;
            }
        }
        return !lists || keep(h, 0);
    }
    for (;;) {
        const size_t size = strcspn(text, "/|");
        const uint32_t line = line_at(h, text, size);
        if (!line || (lists && !keep(h, RESIDENT + line))) return false;
        text += size;
        if (!*text) return !lists || keep(h, 0);
        if (*text++ == '|' && lists && !keep(h, 1)) return false;
    }
}

static void help(Image *image, const Fighter *f, const uint8_t *clean)
{
    /* image_word reads only; the clean image is as long as it needs here. */
    const Image source = {.data = (uint8_t *)(uintptr_t)clean};
    Help *h = calloc(1, sizeof *h);
    uint32_t record[POWERS];
    if (!h) {
        image_fail(image, "no memory", HELP_TABLE);
        return;
    }
    memcpy(h->line[0].text, clean + KEPT, KEPT_SIZE);
    h->line[0].at = KEPT;
    h->count = 1;
    memcpy(h->lines + (KEPT - LINES_FIRST), h->line[0].text, KEPT_SIZE);
    h->next[0] = LINES_FIRST;
    h->next[1] = (KEPT + KEPT_SIZE + 3) & ~3u;
    bool good = untouched(image, clean, HELP_FIRST, sizeof h->records) &&
                untouched(image, clean, LINES_FIRST, sizeof h->lines);
    for (unsigned i = 0; good && i < POWERS; ++i) good = help_text(h, f->help[i], clean, &source, false);
    for (unsigned i = 0; good && i < POWERS; ++i) {
        record[i] = RESIDENT + HELP_FIRST + h->record;
        good = help_text(h, f->help[i], clean, &source, true);
    }
    /* The table may be in another order by now. */
    for (unsigned place = 0; good && place < POWERS; ++place) {
        const uint32_t old = image_word(image, HELP_TABLE + 4 * place);
        unsigned power = 0;
        while (power < POWERS && image_word(&source, HELP_TABLE + 4 * power) != old) ++power;
        good = power < POWERS;
        if (good) image_put(image, HELP_TABLE + 4 * place, record[power]);
    }
    if (good) {
        memcpy(image->data + HELP_FIRST, h->records, sizeof h->records);
        memcpy(image->data + LINES_FIRST, h->lines, sizeof h->lines);
    } else
        image_fail(image, "The help doesn't fit", HELP_TABLE);
    free(h);
}

/* ---- All of it ----------------------------------------------------------- */

void image_fighter(Image *image, const Fighter *f, const uint8_t *clean, const uint8_t *donor)
{
    uint8_t *file = image->data + FIGHTER_FILE_ROM, digest[32];
    if (*image->error) return;
    if (memcmp(file, clean + FIGHTER_FILE_ROM, FIGHTER_FILE_SIZE)) image_fail(image, "The fighter's file has changed", FIGHTER_FILE_ROM);
    words(image, f, clean, true);
    if (*image->error) return;
    memset(file + FIGHTER_POSES, 0xff, FIGHTER_POSES_END - FIGHTER_POSES);
    copies(image, f, clean, donor);
    words(image, f, clean, false);
    colors(image, f, donor);
    if (!*image->error && !fighter_body(file, f, donor)) image_fail(image, "The Trilogy image is damaged", f->donor);
    art(image, f, donor);
    if (*image->error) return;
    Sha sha;
    sha_init(&sha);
    sha_add(&sha, file, FIGHTER_FILE_SIZE);
    sha_end(&sha, digest);
    uint64_t sum = 0;
    for (int i = 0; i < 8; ++i) sum = sum << 8 | digest[i];
    if (sum != f->sum) image_fail(image, "The fighter didn't come out right", f->donor);
    if (f->tier[0]) image_put(image, f->tier[0], image_word(image, f->tier[1]));
    help(image, f, clean);
    if (!*image->error && !fighter_icons(image, f, clean, donor)) image_fail(image, "The icons don't fit", f->donor);
}
