#ifndef AURORA_GLOBALS_H
#define AURORA_GLOBALS_H
#include "process.h"

typedef struct { u32 offset, dimensions; u16 dx, dy; } Frame;
typedef struct { u16 field2; short draw_w, draw_h; } TextureView;
typedef struct { short active; } PaletteView;
enum {
    ACTOR_FLIP_X = 0x10, ACTOR_FLIP_Y = 0x20, ACTOR_SCRIPTED_ANIMATION = 2,
    ANIMATION_PRIMARY = 0, ANIMATION_SECOND_TABLE = 0x104, ANIMATION_LONG_PERIOD = 0xfff
};
#define ANIMATION_PERIOD(c) ((c)->field6A6)
#define FIELD6D4(c) ((c)->field6D4)
static int stage_id, field_8011200C, field_802C1BA4, field_8009F7C0[KIND+1];
static short field_800A63FC[1];
static short field_802E7DE8;
typedef struct { u16 count; Process entry[5]; } Choices;
static Choices near_actions;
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
static Controller *g_player_controller, *field_802ECD90, *field_802909E0;
static TextureView textures[1];
static PaletteView actor_palette_table[1];
static struct { int f14; } field_80111FF0[1];

typedef struct { u32 y, x; } ContactPointYX;
enum {
    PLAYER_EYE = 0x1000, ITEM_USE_EYE = 1,
    ACTION_HELD = 0x504, PLAYER_FORMULA = 0x2000, PLAYER_SHIELD = 0x4000,
    DAMAGE_HP_REMAINING = 0x4000, DAMAGE_HP_DEPLETED = 0x8000,
    STRIKE_INSET_X = 1, STRIKE_BYPASS_STANDING_BLOCK = 2
};
static u16 field_802C198A[6], field_80111C60[6], field_800A5FA0;
static int D_8009F740, field_800C0938, field_8010BCE8;
static u16 field_80111EA6;
static byte field_800A1150[KIND+1];
/* No continuation chains are installed in this practice mode. */
static int field_800A1060[KIND+1], field_800A10D8[KIND+1], D_802909E6;
#endif
