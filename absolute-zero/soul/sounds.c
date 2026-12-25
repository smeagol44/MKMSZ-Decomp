/* A character's sounds among the game's. An event has tracks, a track plays a
 * patch, that a part, and that a recording. The game never uses sixteen such
 * chains, and those of Sub-Zero's voice are free for whoever has his own.
 * Each takes one recording of his. */
#include "build.h"
#include <math.h>
#include <string.h>

enum {
    EVENTS = 0x976d60, TRACKS = 0x979240, PATCHES = 0x947cb8, PARTS = 0x948768, WAVES = 0x94c138, SAMPLES = 0x9b0650,
    EVENT_SIZE = 16, PART_SIZE = 20, UNUSED = 16, WAVE_SIZE = 24, HEAD = 20, TICKS = 240, NOTE_KEY = 0x3c, CENTER_RATE = 22050,
    PATCH_OF = 157, WAVE_OF = 10, /* event 159 plays patch 316 and that part 159 with recording 149; a voice's has its own number */
    SOUND_FILES = 0x1800000, /* past the files that a plan adds */
    VOICES = 0xa3ac8
};
static const uint16_t chains[UNUSED] = {159, 164, 168, 170, 171, 172, 173, 175, 177, 332, 335, 336, 437, 453, 459, 478};
/* What the player says: the descriptor for each occasion and its event. */
static const struct {
    uint8_t descriptor, event;
} said[VOICES_OF_PLAYER] = {{0x20, 31}, {0x21, 32}, {0x27, 38}, {0x28, 39}, {0x25, 36}, {0x26, 37}, {0x23, 34}, {0x24, 35}, {0x2c, 43}, {0x29, 40}, {0x2a, 41}, {0x2b, 42}};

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

void character_sounds(Build *b, const Character *c, Image *image, uint8_t descriptor[SOUNDS_MOST])
{
    unsigned chain[WAVES_MOST] = {0}, used = 0, voices = 0;
    int says[SOUNDS_MOST]; /* the first occasion of a sound of his voice, or -1 */
    bool spoken[WAVES_MOST] = {0};
    uint8_t *data = image->data;
    Word at = SOUND_FILES;
    memset(descriptor, 0, SOUNDS_MOST);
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
        while (!voice && used < UNUSED && taken(c, chains[used])) ++used;
        if (!voice && used == UNUSED) {
            image_fail(image, "The character has too many sounds", i);
            return;
        }
        const unsigned event = chain[i] = voice ? said[voices++].event : chains[used++];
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
            const unsigned event = chain[l->wave] & 0xffff;
            const uint8_t part[PART_SIZE] = {0x64, (uint8_t)l->level, 0x40, 0, NOTE_KEY, 0, 0, 0x7f, 0, 0, (uint8_t)(wave_of(event) >> 8), (uint8_t)wave_of(event),
                                             0, 2, 0x7d, 0, 0, 10, 0x7f, 0x7f};
            memcpy(data + PARTS + PART_SIZE * event, part, PART_SIZE);
            at += track(data + at, l, event + PATCH_OF);
        }
        unsigned event = says[i] >= 0 ? said[says[i]].event : 0;
        for (int k = 0; k < from->layers && !event; ++k) {
            unsigned *own = &chain[from->layer[k].wave];
            if (*own >> 16 || *own < chains[0]) continue;
            event = *own;
            *own |= 1u << 16;
        }
        while (!event && used < UNUSED) {
            if (!taken(c, chains[used])) event = chains[used];
            ++used;
        }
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
    /* His voice, and in what is left of its places the sounds of scripts. */
    bool full[VOICES_OF_PLAYER] = {0};
    for (int i = 0; i < VOICES_OF_PLAYER; ++i) {
        full[i] = c->voice[i] >= 0;
        half(data + VOICES + 2 * i, full[i] ? said[i].descriptor : 0);
        if (full[i]) memmove(data + EVENTS + EVENT_SIZE * said[i].event, data + EVENTS + EVENT_SIZE * b->cast.sound[c->voice[i]].event[0], EVENT_SIZE);
    }
    for (unsigned t = 0; t < c->tokens; ++t) {
        const int name = c->token[t].a;
        if (c->token[t].kind != TOKEN_SOUND || descriptor[name]) continue;
        const int order[] = {10, 11, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0};
        int place = -1;
        for (int i = 0; i < VOICES_OF_PLAYER && place < 0; ++i)
            if (!full[order[i]]) place = order[i];
        if (place < 0) {
            image_fail(image, "The character's animations have too many sounds", (uint32_t)name);
            return;
        }
        full[place] = true;
        descriptor[name] = said[place].descriptor;
        memmove(data + EVENTS + EVENT_SIZE * said[place].event, data + EVENTS + EVENT_SIZE * b->cast.sound[name].event[0], EVENT_SIZE);
    }
}
