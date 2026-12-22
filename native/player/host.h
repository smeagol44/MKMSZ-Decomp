#ifndef AURORA_HOST_H
#define AURORA_HOST_H
/* Private value projections. Never map a ROM, guest pointer or o32 offset
 * onto one of these types. Only named members are shared with the bodies. */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "media.h"
enum { MOTION_STATUS_ACTIVE = 0x8000, MOTION_STATUS_CLEAR = 0x4000 };

typedef uint8_t byte;
typedef uint16_t u16;
typedef uint32_t u32;
typedef void (*Process)(void);
typedef struct {
    byte *pixels;
    union { struct { short height, width; } pair; u32 packed; } size;
    u16 flip;
    short dx, dy;
} Bounds;
typedef struct Actor {
    struct Actor *next;
    u32 scale;
    u16 field90, fieldFC, fieldFE, field100;
    int x, y, z, field38, field3C, fieldD8;
    short layer;
    u32 step, field14, phase, saved_velocity_x, flags, dimensions, fieldE8, fieldDC, fieldE0;
    u16 field78, fieldEC, fieldFA, render, width, height;
    u16 texture, texture_copy, palette, field80, field6A, field6C;
    u32 *descriptor;
    byte *base;
    Bounds *bounds;
} Actor;
typedef struct Controller {
    struct Controller *next, *field640, *field644, *input_source;
    Process entry, saved_entry;
    int (*saved_advance)(u16 *, short);
    short field6A0;
    bool fresh;
    int field14;
    int64_t field628, field630;
    u16 field6DE;
    short wait_ticks;
    Actor *actor, *field63C;
    u16 *input;
    u16 type, request, timer, action, field6A6, field654, field6BE, field6BC, field6C0;
    u16 field6CA, field6CC, field6C4, xp_tally;
    short side_contact, field6B0, field6B2, field6C2, field6C8;
    int field65C, field660, field668, field66C, field678, field688, field69C, field6EC;
    int arg0, floor_y, records, selector;
    u32 field680, field68C, field684;
    short field6D4;
    byte *stream, *field67C;
    uintptr_t args[8];
    /* Separate views of scratch words that have incompatible host types. */
    Process on_tick;
    byte *idle_saved;
    u32 *idle_scan;
} Controller;

#endif
