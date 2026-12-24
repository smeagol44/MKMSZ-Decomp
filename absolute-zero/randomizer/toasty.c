#include "toasty.h"
#include "extension.h"

enum { PAIRS = 0xf0b18, STREAM = 0xf2fc0, STREAM_SIZE = 0xaa5, STRIDE = 80, COLORS = 0xb9008 };

/* One, two or many pixels for each byte; the pairs are in a table, and two
 * bits from another list say which half of it and whether to swap them. */
static bool picture(const uint8_t *donor, uint8_t *out, size_t size)
{
    const uint8_t *at = donor + STREAM + 4, *end = donor + STREAM + STREAM_SIZE;
    size_t swaps = *at++, made = 0, pair = 0;
    if (swaps & 0x80) swaps = (swaps & 0x7f) << 8 | *at++;
    const uint8_t *swap = at;
    if (donor[STREAM] != 0x19 || swaps > (size_t)(end - at)) return false;
    for (at += swaps; made < size;) {
        if (at >= end) return false;
        const uint8_t value = *at & 0x3f, mode = *at++ >> 6;
        size_t count = mode + 1u;
        uint8_t two[2] = {value, value};
        if (mode == 2) {
            if (pair / 4 >= swaps) return false;
            const unsigned bits = swap[pair / 4] >> (6 - 2 * (pair % 4)) & 3, index = 2u * (value | (bits & 1) << 6);
            two[0] = donor[PAIRS + index + (bits >> 1)];
            two[1] = donor[PAIRS + index + 1 - (bits >> 1)];
            count = 2;
            ++pair;
        } else if (mode == 3) {
            if (at >= end) return false;
            count = *at++;
        }
        if (count > size - made) return false;
        for (size_t i = 0; i < count; ++i) out[made++] = two[i & 1];
    }
    return true;
}

bool toasty_picture(const uint8_t *donor, uint32_t pixels[TOASTY_WIDTH * TOASTY_HEIGHT])
{
    uint8_t packed[STRIDE * TOASTY_HEIGHT];
    if (!picture(donor, packed, sizeof packed)) return false;
    for (int y = 0; y < TOASTY_HEIGHT; ++y)
        for (int x = 0; x < TOASTY_WIDTH; ++x) {
            const uint8_t *c = donor + COLORS + 2 * (packed[y * STRIDE + x] & 0x3f);
            const uint32_t color = (uint32_t)c[0] << 8 | c[1];
            const uint32_t r = color >> 11, g = color >> 6 & 31, b = color >> 1 & 31;
            *pixels++ = color & 1 ? 0xff000000u | (b << 3 | b >> 2) << 16 | (g << 3 | g >> 2) << 8 | (r << 3 | r >> 2) : 0;
        }
    return true;
}

/* ---- In play -------------------------------------------------------------- */

enum { DELAY = 19, ODDS = 80 /* in a thousand */, IN = 3, HOLD = 16, OUT = 8, SLIDE = 26,
       STRUCK = 0x2df30 /* back in the function for a hit that wasn't blocked */ };
#define PLAY_EVENT 0x80064950u /* audio_play_event */

void toasty_struck(Toasty *t, const Machine *s)
{
    static const Word heavy[] = {0x800507d0, 0x8005507c, 0x800551a4, 0x80055364, 0x800554f4, 0x800506a0, 0x80050590};
    if (s->cpu.r[31] != 0x80000000u + STRUCK || t->step) return;
    for (size_t i = 0; i < sizeof heavy / sizeof *heavy; ++i)
        if (s->cpu.r[4] == heavy[i]) t->wait = DELAY;
}

void toasty_step(Toasty *t, Machine *s)
{
    t->random = t->random * 1664525u + 1013904223u;
    if (t->step) {
        if (++t->step > IN + HOLD + OUT) t->step = 0;
        if (t->step == IN) stage_call_idle(s, PLAY_EVENT, TOASTY_EVENT, 0);
    } else if (t->wait && !--t->wait && (t->random >> 16) % 1000 < ODDS)
        t->step = 1;
}

int toasty_away(const Toasty *t)
{
    if (!t->step) return -1;
    if (t->step <= IN) return SLIDE * (IN - t->step);
    return t->step <= IN + HOLD ? 0 : SLIDE * (t->step - IN - HOLD);
}
