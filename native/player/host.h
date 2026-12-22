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
typedef struct {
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
    Actor *actor, *field63C;
    u16 *input;
    u16 type, request, timer, action, field6A6, field654, field6BE, field6BC, field6C0;
    u16 field6CA, field6CC, xp_tally;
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

typedef struct { u32 offset, dimensions; u16 dx, dy; } Frame;
typedef struct { u16 field2; short draw_w, draw_h; } TextureView;
typedef struct { short active; } PaletteView;
enum {
    ACTOR_FLIP_X = 0x10, ACTOR_FLIP_Y = 0x20, ACTOR_SCRIPTED_ANIMATION = 2,
    ANIMATION_PRIMARY = 0, ANIMATION_SECOND_TABLE = 0x104, ANIMATION_LONG_PERIOD = 0xfff
};
#define ANIMATION_PERIOD(c) ((c)->field6A6)
#define FIELD6D4(c) ((c)->field6D4)
static int stage_id;
#define SAVED(c) ((c)->idle_saved)
#define SCAN(c) ((c)->idle_scan)
#define func_80028510 controller_find_masked
#define func_80031724 animation_rate_init
#define D_802ECE20 g_current_controller

/* The six map identities stay distinct. Request values come from the image. */
#define field_8009F988 (media->maps[0])
#define D_8009F9A0 (media->maps[1])
#define field_8009F9B8 (media->maps[2])
#define field_8009F9D0 (media->maps[3])
#define field_8009F9E8 (media->maps[4])
#define field_8009FA00 (media->maps[5])
static u16 *field_802E7DFC, *field_80291C08;
static u16 field_800BF2EC[2], field_8009FB8C[KIND+1], field_801AF410;
static u16 stamp_a[12][2], stamp_b[12][2], *field_8009AF94[24], *field_8009AF98[24];
static Process field_8009FB08[24], *field_800A09C4[12], *field_800A0CC4[12], no_specials[KIND+1];
static int *field_800AF340[KIND+1];
static byte field_8009F84C[KIND+1];
static Locomotion field_8009F86C[KIND+1], field_8009F8E4[KIND+1];
static u32 field_801AF3B0[23], field_802C0CF8[23], field_802C0CE8, field_800C1144;
static short field_802E823A, field_800B7574, field_800B7576;
static int field_800C11A4;
static u16 field_802E824A, pickup_state;
static short field_800BF308, field_800EEC20, field_802ECCC8, field_800C11B4, field_800C1F68;
static short field_802C1A04 = 1, field_802C100A = 1, field_802ECE18 = 2;
static int field_800EEC1C, field_8009A8D8, field_8009A8DC, field_802C0FF0, D_802C19D8;
static u32 field_8009A8EC;
static short D_802ECD80, D_800C11A8, field_802ECD88;
static byte field_802C0C80;
static Actor *field_802C19C8, *field_802C1900, *actor_802E83DC, *player_actor;
static Controller *g_current_controller, *g_player_controller, *field_802ECD90, *field_802909E0;
static Controller controller_sentinel;
static TextureView textures[1];
static PaletteView actor_palette_table[1];
static struct { int f14; } field_80111FF0[1];
#endif
