/* SN64 control module and SSEQ event table reader. The layout follows the
 * matched loaders: wess_measure_bank and wess_load_bank (8007E050 and
 * 8007E31C), the driver 1 initializer (80086688), and the module routines
 * from 80088500 to 80088C3C. Records are big-endian in the image and are
 * converted to native structures here, because the resident structures
 * hold 32-bit addresses and N64 byte order. */
#include <byward/wess.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static int16_t be16(const uint8_t *p) { return (int16_t)(uint16_t)(p[0] << 8 | p[1]); }
static void put32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (24 - 8 * i)); }
static size_t align8(size_t x) { return (x + 7) & ~(size_t)7; }

enum {
    TRACK_ENTRY = 12, /* pointers to the header, the labels and the stream */
    MEMORY_END = 8    /* zeros after the last event, and again for the operands of a command there */
};

static int fail(char *error, size_t length, const char *message, unsigned long value)
{
    if (error && length) snprintf(error, length, "%s (0x%lX)", message, value);
    return 0;
}

int wess_bank_load(WessBank *bank, const uint8_t *image, size_t size, const WessLayout *layout, char *error,
                   size_t length)
{
    memset(bank, 0, sizeof *bank);
    if (size < layout->samples || size < layout->module + 0x38 || size < layout->pan_gain + 256 ||
        size < layout->sfx + 10ull * layout->sfx_count)
        return fail(error, length, "image too small", (unsigned long)size);
    const uint8_t *module = image + layout->module;
    if (memcmp(module, "SN64", 4) || be32(module + 4) != 2)
        return fail(error, length, "no SN64 version 2 module", layout->module);
    if (module[0x10]) return fail(error, length, "compressed control body", module[0x10]);
    uint32_t body = be32(module + 0x18);
    size_t pos = layout->module + 0x38, end = pos + body;
    if (end > size) return fail(error, length, "control body past image", (unsigned long)end);
    const uint8_t *counts = module + 0x24;
    bank->patch_count = be16(counts);
    bank->subpatch_count = be16(counts + 4);
    bank->wave_count = be16(counts + 8);
    if (be16(counts + 2) != 4 || be16(counts + 6) != 20 || be16(counts + 10) != 24)
        return fail(error, length, "unexpected record strides", layout->module + 0x24);

    bank->patches = calloc((size_t)bank->patch_count, sizeof *bank->patches);
    bank->subpatches = calloc((size_t)bank->subpatch_count, sizeof *bank->subpatches);
    bank->waves = calloc((size_t)bank->wave_count, sizeof *bank->waves);
    if (!bank->patches || !bank->subpatches || !bank->waves) goto memory;
    for (int i = 0; i < bank->patch_count; i++, pos += 4) {
        bank->patches[i].count = image[pos];
        bank->patches[i].first = be16(image + pos + 2);
        if (bank->patches[i].count && (bank->patches[i].first < 0 ||
            bank->patches[i].first + bank->patches[i].count > bank->subpatch_count))
            return wess_bank_free(bank), fail(error, length, "patch range", (unsigned long)i);
    }
    pos = align8(pos);
    for (int i = 0; i < bank->subpatch_count; i++, pos += 20) {
        const uint8_t *p = image + pos;
        WessSubpatch *s = &bank->subpatches[i];
        s->priority = p[0]; s->level = p[1]; s->pan = (int8_t)p[2]; s->key = p[4];
        s->fine = (int8_t)p[5]; s->low = p[6]; s->high = p[7];
        s->bend_down = (int8_t)p[8]; s->bend_up = (int8_t)p[9]; s->wave = be16(p + 10);
        s->attack_ms = (uint16_t)be16(p + 12); s->decay_ms = (uint16_t)be16(p + 14);
        s->release_ms = (uint16_t)be16(p + 16); s->attack_level = p[18]; s->decay_level = p[19];
        if (s->wave < 0 || s->wave >= bank->wave_count)
            return wess_bank_free(bank), fail(error, length, "subpatch wave", (unsigned long)i);
    }
    pos = align8(pos);
    for (int i = 0; i < bank->wave_count; i++, pos += 24) {
        const uint8_t *p = image + pos;
        WessWave *w = &bank->waves[i];
        w->offset = be32(p); w->length = be32(p + 4); w->kind = p[8];
        w->tuning_cents = (int32_t)be32(p + 12); w->loop = (int32_t)be32(p + 16);
    }
    /* Loop header: four halfwords, loop count third and book count fourth. */
    bank->loop_count = be16(image + pos + 4);
    bank->book_count = be16(image + pos + 6);
    pos += 8;
    if (bank->book_count != bank->wave_count)
        return wess_bank_free(bank), fail(error, length, "one book per waveform expected", pos);
    bank->loops = calloc((size_t)bank->loop_count + 1, sizeof *bank->loops);
    bank->books = calloc((size_t)bank->book_count, sizeof *bank->books);
    if (!bank->loops || !bank->books) goto memory;
    for (int i = 0; i < bank->loop_count; i++, pos += 48) {
        WessLoop *l = &bank->loops[i];
        l->start = be32(image + pos); l->end = be32(image + pos + 4); l->count = be32(image + pos + 8);
        for (int j = 0; j < 16; j++) l->state[j] = be16(image + pos + 12 + 2 * j);
    }
    for (int i = 0; i < bank->book_count; i++, pos += 264) {
        WessBook *b = &bank->books[i];
        b->order = (int32_t)be32(image + pos); b->predictors = (int32_t)be32(image + pos + 4);
        if (b->order != 2 || b->predictors < 1 || b->predictors > 8)
            return wess_bank_free(bank), fail(error, length, "book shape", (unsigned long)i);
        for (int j = 0; j < 16 * b->predictors; j++) b->coef[j] = be16(image + pos + 8 + 2 * j);
    }
    if (pos != end) return wess_bank_free(bank), fail(error, length, "control body size", pos);
    for (int i = 0; i < bank->wave_count; i++) {
        WessWave *w = &bank->waves[i];
        if (w->loop < -1 || w->loop >= bank->loop_count || w->kind != 0)
            return wess_bank_free(bank), fail(error, length, "waveform record", (unsigned long)i);
    }

    /* SSEQ follows the control body directly. */
    const uint8_t *sseq = image + end;
    if (end + 0x20 > size || memcmp(sseq, "SSEQ", 4) || be32(sseq + 4) != 2)
        return wess_bank_free(bank), fail(error, length, "no SSEQ table", end);
    bank->event_count = (uint16_t)be16(sseq + 0xE);
    uint32_t table = be32(sseq + 0x18);
    size_t entries = end + 0x20, payload = entries + table;
    if (table != 16u * (uint32_t)bank->event_count || payload > size)
        return wess_bank_free(bank), fail(error, length, "event table size", table);
    /* wess_read_event, 800880EC: a table of three pointers for each track,
     * aligned to eight bytes, then the tracks with their labels. */
    size_t labels = 0, tracks = 0, memory_size = 0;
    for (int e = 0; e < bank->event_count; e++) {
        const uint8_t *row = image + entries + 16 * e;
        const size_t p = payload + be32(row + 8), length_of = be32(row + 4);
        if (p > size || length_of > size - p) return wess_bank_free(bank), fail(error, length, "event extent", p);
        tracks += (uint16_t)be16(row);
        memory_size = align8(memory_size + TRACK_ENTRY * (size_t)(uint16_t)be16(row)) + length_of;
    }
    bank->events = calloc((size_t)bank->event_count + 1u, sizeof *bank->events);
    WessTrackData *track_store = calloc(tracks ? tracks : 1, sizeof *track_store);
    bank->memory = calloc(memory_size + 2 * MEMORY_END, 1);
    bank->memory_size = memory_size + MEMORY_END;
    if (!bank->events || !track_store || !bank->memory) { free(track_store); goto memory; }
    bank->events[0].tracks = track_store; /* wess_bank_free finds them here */
    uint8_t *const loaded = bank->memory;
    size_t cursor = 0, sample_end = 0;
    for (int e = 0; e < bank->event_count; e++) {
        const uint8_t *row = image + entries + 16 * e;
        WessEvent *event = &bank->events[e];
        event->track_count = (uint16_t)be16(row);
        event->tracks = track_store;
        uint8_t *entry = loaded + cursor;
        size_t p = align8(cursor + TRACK_ENTRY * (size_t)event->track_count);
        const size_t stop = p + be32(row + 4);
        cursor = stop;
        memcpy(loaded + p, image + payload + be32(row + 8), stop - p);
        for (int t = 0; t < event->track_count; t++, track_store++, entry += TRACK_ENTRY) {
            const uint8_t *h = loaded + p;
            WessTrackData *d = track_store;
            if (p + 20 > stop) return wess_bank_free(bank), fail(error, length, "track header", p);
            d->kind = h[0]; d->control15 = h[1]; d->patch = be16(h + 2); d->pitch_bend = be16(h + 4);
            d->level = h[6]; d->pan = h[7]; d->field8 = h[8]; d->mask = h[9];
            d->pulses_per_beat = be16(h + 10); d->tempo = be16(h + 12); d->label_count = be16(h + 14);
            d->length = be32(h + 16);
            const size_t stream = p + 20 + 4 * (size_t)(d->label_count < 0 ? 0 : d->label_count);
            if (d->label_count < 0 || stream > stop || !d->length || d->length > stop - stream || d->patch < 0 ||
                d->patch >= bank->patch_count)
                return wess_bank_free(bank), fail(error, length, "track extent", p);
            put32(entry, layout->events + (uint32_t)p);
            put32(entry + 4, layout->events + (uint32_t)p + 20);
            put32(entry + 8, layout->events + (uint32_t)stream);
            labels += (size_t)d->label_count;
            d->stream = loaded + stream;
            p = stream + d->length;
        }
    }
    bank->label_store = calloc(labels ? labels : 1, sizeof *bank->label_store);
    if (!bank->label_store) goto memory;
    uint32_t *l = bank->label_store;
    for (WessTrackData *d = bank->events[0].tracks; tracks--; l += d->label_count, d++) {
        d->labels = l;
        for (int i = 0; i < d->label_count; i++) {
            l[i] = be32(d->stream - 4 * (d->label_count - i));
            if (l[i] >= d->length) return wess_bank_free(bank), fail(error, length, "label target", l[i]);
        }
    }
    for (int i = 0; i < bank->wave_count; i++)
        if (bank->waves[i].offset + bank->waves[i].length > sample_end)
            sample_end = bank->waves[i].offset + bank->waves[i].length;
    if (layout->samples + sample_end > size)
        return wess_bank_free(bank), fail(error, length, "sample block past image", sample_end);
    bank->samples = image + layout->samples;
    bank->sample_size = sample_end;
    for (int i = 0; i < 128; i++) bank->pan_gain[i] = be16(image + layout->pan_gain + 2 * i);
    bank->sfx = calloc(layout->sfx_count + 1u, sizeof *bank->sfx);
    if (!bank->sfx) goto memory;
    bank->sfx_count = layout->sfx_count;
    for (unsigned i = 0; i < bank->sfx_count; i++) {
        const uint8_t *p = image + layout->sfx + 10 * i;
        WessSfx *s = &bank->sfx[i];
        s->sequence = (uint16_t)be16(p); s->level = p[3];
        s->level_range = (uint16_t)be16(p + 4); s->base_bend = (uint16_t)be16(p + 6); s->bend_range = (uint16_t)be16(p + 8);
        if (s->sequence >= bank->event_count)
            return wess_bank_free(bank), fail(error, length, "sound descriptor", (unsigned long)i);
    }
    return 1;
memory:
    wess_bank_free(bank);
    return fail(error, length, "out of memory", 0);
}

void wess_bank_free(WessBank *bank)
{
    free(bank->patches); free(bank->subpatches); free(bank->waves);
    free(bank->loops); free(bank->books);
    if (bank->events) free(bank->events[0].tracks);
    free(bank->events); free(bank->label_store); free(bank->memory); free(bank->sfx);
    memset(bank, 0, sizeof *bank);
}
