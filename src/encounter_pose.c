#include "action_calls.h"

typedef struct {
    byte pad0[0x18];
    short matrix[9];
    byte pad2A[2];
    int x, y, z;
    byte pad38[0xC];
    int frame;
} Pose;

static __inline__ int swap16(u16 a)
{
    u32 u = (u32)a << 16;
    u32 s = u >> 24;
    s |= ((int)u >> 8) & 0xFF00;
    return (short)s;
}

/* Nine 10-bit sign-and-magnitude coefficients, high bit first. */
#define COEFFICIENT() \
    value = 0; \
    for (j = 9; j >= 0; j--) { \
        if ((*p >> (7 - bit)) & 1) \
            value |= 1 << (j + 6); \
        if (++bit >= 8) { \
            bit = 0; \
            p++; \
        } \
    } \
    if (value & 0x8000) \
        magnitude = -(value & 0x7FFF); \
    else \
        magnitude = value & 0x7FFF; \
    *out++ = (u32)magnitude >> 2

/* The empty GCC inputs keep the stream and pose reads in stock order.
 * They emit no instructions. Reused registers have disjoint lifetimes.
 * The reverse path completes count before the final frames byte. */
static __inline__ int step_pose(int reverse)
{
    register Controller *ctl __asm__("$3");
    register u32 *header __asm__("$7");
    register u32 mask __asm__("$9");
    register Actor *actor __asm__("$8");
    u32 first;
    register u32 second __asm__("$4");
    register byte *data __asm__("$7");
    register u32 count_reg __asm__("$6");
    register int bit __asm__("$8");
    register short *out __asm__("$9");
    int count, frames, frame;
    int magnitude, i, value, j;
    u32 index;
    Pose *base;
    byte *p;
    u32 partial;

    ctl = g_current_controller;
    header = (u32 *)ctl->stream;
    __asm__ __volatile__("" : : "r"(header));
    mask = 0xFF0000;
    actor = ctl->actor;
    first = header[0];
    second = header[1];
    base = (Pose *)actor->bounds;
    __asm__ __volatile__("" : : "r"(base));
    data = (byte *)(header + 2);

    /* The first two words are little endian. */
    count_reg = first >> 24;
    count_reg |= ((int)first >> 8) & 0xFF00;
    count_reg |= (first << 8) & mask;
    partial = (second >> 24) | (((int)second >> 8) & 0xFF00);
    frame = base->frame;
    partial |= (second << 8) & mask;
    count_reg |= first << 24;
    if (reverse)
        __asm__ __volatile__("" : : "r"(count_reg));
    frames = partial | (second << 24);
    count = count_reg;

    if (reverse) {
        frame = (u32)frame - 1;
        if (frame <= 0)
            frame = frames;
    } else {
        frame = (u32)frame + 1;
        if (frame >= frames)
            frame = 1;
    }
    base->frame = frame;
    for (i = 0; i < count; i++) {
        index = (u32)frame + (u32)i * frames;
        bit = 0;
        p = data + index * 18;
        out = base[i].matrix;
        COEFFICIENT(); COEFFICIENT(); COEFFICIENT();
        COEFFICIENT(); COEFFICIENT(); COEFFICIENT();
        COEFFICIENT(); COEFFICIENT(); COEFFICIENT();
        /* After 90 bits, skip the rest of byte 11 before reading XYZ. */
        __asm__ __volatile__("" : : "r"(p));
        p++;
        base[i].x = swap16(((u16 *)p)[0]);
        base[i].y = swap16(((u16 *)p)[1]);
        base[i].z = swap16(((u16 *)p)[2]);
    }
    return frame;
}

int func_800672B0(void)
{
    return step_pose(0);
}

int func_80067754(void)
{
    return step_pose(1);
}
