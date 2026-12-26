/* A character's sounds among the game's. An event has tracks, a track plays a
 * patch, that a part, and that a recording. The game never uses sixteen such
 * chains, and those of Sub-Zero's voice are free for whoever has his own.
 * Each takes one recording of his. */
#include "build.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum {
    EVENTS = 0x976d60, TRACKS = 0x979240, PATCHES = 0x947cb8, PARTS = 0x948768, WAVES = 0x94c138, SAMPLES = 0x9b0650,
    EVENT_SIZE = 16, PART_SIZE = 20, UNUSED = 16, WAVE_SIZE = 24, HEAD = 20, TICKS = 240, NOTE_KEY = 0x3c, CENTER_RATE = 22050,
    PATCH_OF = 157, WAVE_OF = 10, /* event 159 plays patch 316 and that part 159 with recording 149; a voice's has its own number */
    SOUND_FILES = 0x1800000, /* past the files that a plan adds */
    VOICES = 0xa3ac8, SPEAKS = 0x8000 /* the chain is a place of his voice */
};
static const uint16_t chains[UNUSED] = {159, 164, 168, 170, 171, 172, 173, 175, 177, 332, 335, 336, 437, 453, 459, 478};
/* What the player says: the descriptor for each occasion and its event. */
static const struct {
    uint8_t descriptor, event;
} said[VOICES_OF_PLAYER] = {{0x20, 31}, {0x21, 32}, {0x27, 38}, {0x28, 39}, {0x25, 36}, {0x26, 37}, {0x23, 34}, {0x24, 35}, {0x2c, 43}, {0x29, 40}, {0x2a, 41}, {0x2b, 42}};

unsigned character_voice(int occasion)
{
    return said[occasion].event;
}
static void half(uint8_t *p, unsigned n)
{
    p[0] = (uint8_t)(n >> 8);
    p[1] = (uint8_t)n;
}
static void whole(uint8_t *p, uint32_t n)
{
    half(p, n >> 16);
    half(p + 2, n & 0xffff);
}

/* The two footsteps among them stay with whoever asks for them by number. */
static bool taken(const Character *c, unsigned event)
{
    for (unsigned i = 0; i < c->sounds; ++i)
        if (c->sound[i].game == (int)event) return true;
    return false;
}

static unsigned wave_of(unsigned event)
{
    return event < chains[0] ? event : event - WAVE_OF;
}

static uint8_t *later(uint8_t *p, unsigned ticks)
{
    for (int shift = 21; shift > 0; shift -= 7)
        if (ticks >> shift) *p++ = (uint8_t)(0x80 | (ticks >> shift & 127));
    *p++ = (uint8_t)(ticks & 127);
    return p;
}

static uint32_t track(uint8_t *out, const SoundLayer *layer, unsigned patch)
{
    uint8_t *p = out + HEAD;
    unsigned now = 0;
    if (layer->volume != 127) {
        *p++ = 0;
        *p++ = 0x0c;
        *p++ = (uint8_t)layer->volume;
    }
    for (int i = 0; i < layer->plays; ++i) {
        const unsigned from = (unsigned)lround(layer->play[i][0] * TICKS), to = (unsigned)lround((layer->play[i][0] + layer->play[i][1]) * TICKS);
        const uint8_t on[] = {0x11, (uint8_t)(NOTE_KEY + layer->pitch), 0x7f}, off[] = {0x12, (uint8_t)(NOTE_KEY + layer->pitch)};
        p = later(p, from > now ? from - now : 0);
        memcpy(p, on, sizeof on);
        p = later(p + sizeof on, to > from ? to - from : 1);
        memcpy(p, off, sizeof off);
        p += sizeof off;
        now = to > from ? to : from + 1;
    }
    *p++ = 0;
    *p++ = 0x22;
    while ((p - out) & 3) *p++ = 0;
    const uint8_t head[HEAD] = {0, 0, (uint8_t)(patch >> 8), (uint8_t)patch, 0, 0, 0x7f, 0x40, 0, 0, 0, 0x78, 0, 0x78};
    memcpy(out, head, HEAD);
    whole(out + 16, (uint32_t)(p - out - HEAD));
    return (uint32_t)(p - out);
}

void character_sounds(Build *b, const Character *c, Image *image)
{
    unsigned chain[WAVES_MOST] = {0}, used = 0, voices = 0;
    int says[SOUNDS_MOST]; /* the first occasion of a sound of his voice, or -1 */
    bool spoken[WAVES_MOST] = {0};
    /* The chains that nobody uses, and the places of a voice that says nothing. */
    uint16_t spare[UNUSED + VOICES_OF_PLAYER];
    unsigned spares = 0;
    for (unsigned i = 0; i < UNUSED; ++i)
        if (!taken(c, chains[i])) spare[spares++] = chains[i];
    for (unsigned i = 0; i < VOICES_OF_PLAYER; ++i)
        if (c->voice[i] < 0) spare[spares++] = said[i].event;
    uint8_t *data = image->data;
    Word at = SOUND_FILES;
    for (unsigned i = 0; i < c->sounds; ++i) {
        says[i] = -1;
        for (int k = VOICES_OF_PLAYER - 1; k >= 0; --k)
            if (c->voice[k] == (int)i) says[i] = k;
        for (int k = 0; says[i] >= 0 && k < c->sound[i].layers; ++k) spoken[c->sound[i].layer[k].wave] = true;
    }
    for (unsigned i = 0; i < c->waves; ++i) {
        const SoulSound *s = &c->wave[i].sound;
        while (spoken[i] && voices < VOICES_OF_PLAYER && c->voice[voices] < 0) ++voices;
        const bool voice = spoken[i] && voices < VOICES_OF_PLAYER;
        if (!voice && used == spares) {
            image_fail(image, "The character has too many sounds", i);
            return;
        }
        const unsigned event = chain[i] = voice ? said[voices++].event : spare[used++];
        if (voice) chain[i] |= SPEAKS;
        uint8_t *wave = data + WAVES + WAVE_SIZE * wave_of(event);
        if ((Word)s->count > (IMAGE_SIZE - at) / 2 - 64) {
            image_fail(image, "The character's sounds are too long", i);
            return;
        }
        for (int k = 0; k < s->count; ++k) half(data + at + 2 * k, (uint16_t)s->samples[k]);
        memset(wave, 0, WAVE_SIZE);
        whole(wave, at - SAMPLES);
        whole(wave + 4, 2 * (uint32_t)s->count);
        wave[8] = 1; /* plain samples */
        whole(wave + 12, (uint32_t)(int32_t)lround(1200 * log2((double)s->rate / CENTER_RATE)));
        whole(wave + 16, ~0u);
        at = (at + 2 * (Word)s->count + 15) & ~15u;
    }
    for (unsigned i = 0; i < c->sounds; ++i) {
        const CharacterSound *from = &c->sound[i];
        CastSound *to = &b->cast.sound[i];
        to->plain = from->plain;
        to->count = 1;
        to->event[0] = (uint16_t)(from->game >= 0 ? from->game : 0);
        if (!from->layers) continue;
        /* Several sounds can share a recording. The part belongs to it, and
         * so its level does too; an event of its own comes from the first of
         * its recordings that has one left, or from an unused chain. */
        const Word start = at;
        for (int k = 0; k < from->layers; ++k) {
            const SoundLayer *l = &from->layer[k];
            const unsigned event = chain[l->wave] & 0x7fff;
            const uint8_t part[PART_SIZE] = {0x64, (uint8_t)l->level, 0x40, 0, NOTE_KEY, 0, 0, 0x7f, 0, 0, (uint8_t)(wave_of(event) >> 8), (uint8_t)wave_of(event),
                                             0, 2, 0x7d, 0, 0, 10, 0x7f, 0x7f};
            memcpy(data + PARTS + PART_SIZE * event, part, PART_SIZE);
            at += track(data + at, l, event + PATCH_OF);
        }
        unsigned event = says[i] >= 0 ? said[says[i]].event : 0;
        for (int k = 0; k < from->layers && !event; ++k) {
            unsigned *own = &chain[from->layer[k].wave];
            if (*own >> 16 || *own & SPEAKS) continue;
            event = *own;
            *own |= 1u << 16;
        }
        if (!event && used < spares) event = spare[used++];
        if (!event) {
            image_fail(image, "The character has too many sounds", i);
            return;
        }
        uint8_t *row = data + EVENTS + EVENT_SIZE * event;
        memset(row, 0, EVENT_SIZE);
        half(row, (unsigned)from->layers);
        whole(row + 4, at - start);
        whole(row + 8, start - TRACKS);
        to->event[0] = (uint16_t)event;
        at = (at + 15) & ~15u;
    }
    for (unsigned i = 0; i < c->sounds; ++i)
        for (int k = 0; k < c->sound[i].any_count; ++k) {
            b->cast.sound[i].event[k] = b->cast.sound[c->sound[i].any[k]].event[0];
            b->cast.sound[i].count = (uint8_t)c->sound[i].any_count;
        }
    /* His voice. */
    for (int i = 0; i < VOICES_OF_PLAYER; ++i) {
        const bool full = c->voice[i] >= 0;
        half(data + VOICES + 2 * i, full ? said[i].descriptor : 0);
        if (full) memmove(data + EVENTS + EVENT_SIZE * said[i].event, data + EVENTS + EVENT_SIZE * b->cast.sound[c->voice[i]].event[0], EVENT_SIZE);
    }
}

/* The spare cartridge chains cannot hold two full voices. Append a larger
 * control module to the private session image. Existing event numbers and
 * sample offsets keep their meanings. Only the rival's book refers to the
 * new events. Both the simulation and the device read the very same bank. */
static unsigned rounded(unsigned n) { return (n + 7u) & ~7u; }

size_t rival_sounds(Build *body, const Character *c, Image *image)
{
    enum { MODULE = PATCHES - 0x38, SEQUENCE = EVENTS - 32, BOOK = 264 };
    const unsigned patches = image_word(image, MODULE + 0x24) >> 16;
    const unsigned parts = image_word(image, MODULE + 0x28) >> 16;
    const unsigned waves = image_word(image, MODULE + 0x2c) >> 16;
    const unsigned events = (TRACKS - EVENTS) / EVENT_SIZE;
    const unsigned loops = WAVES + waves * WAVE_SIZE;
    if (rounded(PATCHES + 4 * patches) != PARTS || rounded(PARTS + PART_SIZE * parts) != WAVES ||
        loops + 8 + waves * BOOK > SEQUENCE || image_word(image, MODULE) != 0x534e3634 ||
        image_word(image, SEQUENCE) != 0x53534551) {
        image_fail(image, "Unexpected sound module", MODULE);
        return 0;
    }
    unsigned layers = 0, extra = 0;
    size_t sample_bytes = 0, track_bytes = 0;
    for (unsigned i = 0; i < c->waves; ++i) sample_bytes += 2u * (size_t)c->wave[i].sound.count;
    for (unsigned i = 0; i < c->sounds; ++i) {
        layers += (unsigned)c->sound[i].layers;
        if (c->sound[i].layers) ++extra;
    }
    for (unsigned i = 0; i < events; ++i) {
        unsigned row = EVENTS + EVENT_SIZE * i;
        unsigned from = image_word(image, row + 8), size = image_word(image, row + 4);
        if (from > IMAGE_SIZE - TRACKS || size > IMAGE_SIZE - TRACKS - from) {
            image_fail(image, "Sound track outside session", i);
            return 0;
        }
        track_bytes += size;
    }
    const unsigned patch = 0x38, part = rounded(patch + 4 * (patches + layers));
    const unsigned wave = rounded(part + PART_SIZE * (parts + layers));
    const unsigned loop = wave + WAVE_SIZE * (waves + c->waves);
    const unsigned seq = loop + SEQUENCE - loops + BOOK * c->waves;
    const unsigned table = seq + 32, payload = table + EVENT_SIZE * (events + extra);
    /* Two VLQs of at most four bytes and five command bytes per note.
     * Include the track's header, volume, terminator and alignment. */
    size_t total = IMAGE_SIZE + payload + track_bytes + layers * (HEAD + 8 + 13 * PLAYS_MOST) + sample_bytes;
    if (total > UINT32_MAX) {
        image_fail(image, "Opponent bank too large", 0);
        return 0;
    }
    uint8_t *data = realloc(image->data, total);
    if (!data) {
        image_fail(image, "No memory for opponent sounds", 0);
        return 0;
    }
    image->data = data;
    uint8_t *out = data + IMAGE_SIZE;
    memset(out, 0, total - IMAGE_SIZE);
    memcpy(out, data + MODULE, patch);
    whole(out + 0x18, seq - patch);
    half(out + 0x24, patches + layers);
    half(out + 0x28, parts + layers);
    half(out + 0x2c, waves + c->waves);
    memcpy(out + patch, data + PATCHES, patches * 4);
    memcpy(out + part, data + PARTS, parts * PART_SIZE);
    memcpy(out + wave, data + WAVES, waves * WAVE_SIZE);
    memcpy(out + loop, data + loops, SEQUENCE - loops);
    half(out + loop + 6, waves + c->waves);
    /* SN64 has one book per wave even for PCM, which ignores the book. */
    for (unsigned i = 0; i < c->waves; ++i)
        memcpy(out + seq - (i + 1) * BOOK, data + SEQUENCE - BOOK, BOOK);
    memcpy(out + seq, data + SEQUENCE, 32 + events * EVENT_SIZE);
    half(out + seq + 14, events + extra);
    whole(out + seq + 24, (events + extra) * EVENT_SIZE);
    unsigned at = payload;
    for (unsigned i = 0; i < events; ++i) {
        unsigned row = EVENTS + i * EVENT_SIZE, size = image_word(image, row + 4);
        memcpy(out + at, data + TRACKS + image_word(image, row + 8), size);
        whole(out + table + i * EVENT_SIZE + 8, at - payload);
        at += size;
    }
    unsigned next = events, used = 0;
    for (unsigned i = 0; i < c->sounds; ++i) {
        const CharacterSound *from = c->sound + i;
        CastSound *sound = body->cast.sound + i;
        sound->plain = from->plain;
        sound->count = 1;
        sound->event[0] = (uint16_t)(from->game >= 0 ? from->game : 0);
        if (!from->layers) continue;
        const unsigned start = at;
        for (int j = 0; j < from->layers; ++j, ++used) {
            const SoundLayer *l = &from->layer[j];
            uint8_t *p = out + patch + 4 * (patches + used);
            p[0] = 1;
            half(p + 2, parts + used);
            uint8_t record[PART_SIZE] = {0x64, (uint8_t)l->level, 0x40, 0, NOTE_KEY, 0, 0, 127, 0, 0,
                                         0, 0, 0, 2, 125, 0, 0, 10, 127, 127};
            half(record + 10, waves + (unsigned)l->wave);
            memcpy(out + part + PART_SIZE * (parts + used), record, PART_SIZE);
            at += track(out + at, l, patches + used);
        }
        uint8_t *row = out + table + EVENT_SIZE * next;
        half(row, (unsigned)from->layers);
        whole(row + 4, at - start);
        whole(row + 8, start - payload);
        sound->event[0] = (uint16_t)next++;
    }
    for (unsigned i = 0; i < c->sounds; ++i) {
        const CharacterSound *from = c->sound + i;
        if (!from->any_count) continue;
        CastSound *sound = body->cast.sound + i;
        sound->count = (uint8_t)from->any_count;
        for (int j = 0; j < from->any_count; ++j) sound->event[j] = body->cast.sound[from->any[j]].event[0];
    }
    for (unsigned i = 0; i < c->waves; ++i) {
        const SoulSound *s = &c->wave[i].sound;
        uint8_t *w = out + wave + WAVE_SIZE * (waves + i);
        whole(w, IMAGE_SIZE + at - SAMPLES);
        whole(w + 4, 2u * (unsigned)s->count);
        w[8] = 1;
        whole(w + 12, (uint32_t)(int32_t)lround(1200 * log2((double)s->rate / CENTER_RATE)));
        whole(w + 16, ~0u);
        for (int k = 0; k < s->count; ++k, at += 2) half(out + at, (uint16_t)s->samples[k]);
    }
    return IMAGE_SIZE + at;
}
