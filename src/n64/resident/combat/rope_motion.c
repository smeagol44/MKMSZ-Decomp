/* Motion process of one rope from table C. It draws a working copy of the
 * record, swings and extends a carried controller, and moves the paired
 * scene blocks while the rope travels. 800366B4 starts one per rope.
 *
 * The actor request is not checked. ACTOR therefore names a guest record.
 * block_y is only assigned for records with flag 8000, so the stock value
 * of $s7 on entry is captured. See docs/campaigns/omega/15/omega15.md. */
#include "action_calls.h"
#include "target_access.h"
#include "moving_record.h"
#include "scene_block.h"
#include "scene_playback.h"
#include "palette_slots.h"
#include "upload_queue.h"

extern Actor *actor_alloc(void);
extern void func_80025230(void);
extern int palette_acquire(byte *source, short count, short mode);
extern signed char sfx_attenuate_level(int slot, int x);
extern signed char sfx_pan_at_world_x(int x);
extern void sfx_play_at_level(int slot, int tag, int pan, int level);
extern void sfx_play_panned(int slot, int tag, int pan);
extern void vector_normalize_xy(int *v, int *out);
extern byte field_800B18B0[];
extern Texture textures[];
#define ROPE_TEXTURE 0x10

typedef struct { int x, y, z, pad; } Vec4;
#define C g_current_controller
#define ROPE field_80111FF0[index]
#define ACTOR TARGET_RECORD(Actor, actor)
#define BLOCK(n) scene_blocks[work->f18[n]].y
#define OBJECT(n) scene_objects[work->f18[n]]

#define SHIFT(op) \
    if (work->f18[0] != 2) { \
        BLOCK(1) op 15; \
        OBJECT(2).transform[SCENE_Y] op 15; \
    } else { \
        BLOCK(1) op 15; \
        OBJECT(2).transform[SCENE_Y] op 15; \
        BLOCK(3) op 15; \
        OBJECT(4).transform[SCENE_Y] op 15; \
    }

#define PROJECT() \
    C->field65C = sway; \
    C->field670 = C->field660 - ROPE.x; \
    C->field674 = C->field664 - ROPE.y; \
    in.x = C->field670; \
    in.y = C->field674; \
    in.z = 0; \
    vector_normalize_xy(&in.x, &out.x); \
    out.x = 0; \
    C->field670 = 0; \
    C->field674 = out.y; \
    work->points[1].dx = C->field668 * out.x >> 17; \
    work->points[1].dy = C->field668 * out.y >> 17; \
    work->points[1].dz = ROPE.points[0].dz; \
    C->field660 = (C->field668 * out.x >> 17) + ROPE.x + ROPE.points[0].dx; \
    C->field664 = (C->field668 * out.y >> 17) + ROPE.y + ROPE.points[0].dy;

#define TAIL() \
    work->points[2].dx = work->points[1].dx; \
    work->points[2].dy = ROPE.points[ROPE.count - 1].dy; \
    work->points[2].dz = ROPE.points[ROPE.count - 1].dz;

#define ANCHOR() \
    work->points[0].dx = ROPE.points[0].dx; \
    work->points[0].dy = ROPE.points[0].dy; \
    work->points[0].dz = ROPE.points[0].dz; \
    work->count = 3;

void rope_run_motion(void)
{
    Vec4 in, out;
    int index = C->args[6];
    MovingRecord *work = (MovingRecord *)C->args[7];
    int pause = 0;
    int palette, top, bottom, block_y, sway;
    Actor *actor;
    register int incoming __asm__("$23");

    __asm__("" : "=r"(incoming));
    block_y = incoming;
    actor = actor_alloc();
    actor_list_insert(actor, &active_actors);
    palette = palette_acquire(field_800B18B0, 0x100, 0) - 128;
    ACTOR->draw_kind = 2;
    ACTOR->base = (byte *)work;
    ACTOR->field6A = textures[ROPE_TEXTURE].field2 & 255;
    ACTOR->field6C = (u16)textures[ROPE_TEXTURE].field2 >> 8;
    ACTOR->width = (u16)textures[ROPE_TEXTURE].draw_w * 2;
    ACTOR->height = textures[ROPE_TEXTURE].draw_h;
    ACTOR->texture = ROPE_TEXTURE;
    ACTOR->field80 = field_80290A00[palette].active;
    ACTOR->palette = palette;
    ACTOR->channels[0][0] = ACTOR->channels[1][0] = ACTOR->channels[2][0] = 64;
    ACTOR->channels[0][1] = ACTOR->channels[1][1] = ACTOR->channels[2][1] = 64;
    ACTOR->channels[0][2] = ACTOR->channels[1][2] = ACTOR->channels[2][2] = 64;
    ACTOR->channels[0][3] = ACTOR->channels[1][3] = ACTOR->channels[2][3] = 64;

    work->x = ROPE.x;
    bottom = work->y = ROPE.y;
    work->z = ROPE.z;
    work->points[0].dx = ROPE.points[0].dx;
    work->points[0].dy = ROPE.points[0].dy;
    work->points[0].dz = ROPE.points[0].dz;
    work->count = 2;
    work->points[1].dx = ROPE.points[ROPE.count - 1].dx;
    work->points[1].dy = ROPE.points[ROPE.count - 1].dy;
    work->points[1].dz = ROPE.points[ROPE.count - 1].dz;
    top = bottom;
    bottom += 160;
    if (work->f14 & 0x8000)
        block_y = BLOCK(1);
    C->field680 = index;
    C->field644 = 0;

    for (;;) {
        if (work->h == 0) {
            controller_wait(2);
            continue;
        }
        if (C->field644 == 0) {
            ANCHOR();
            sway = 0;
            C->field65C = 0;
            C->field660 = C->field660;
            if (work->f14 & 0x8000) {
                if (ROPE.f14 & 0x4000) {
                    ROPE.f14 |= 0x2000;
                    if (work->y < bottom) {
                        if (work->y == top) {
                            int pan = sfx_pan_at_world_x(OBJECT(2).transform[SCENE_X]);
                            sfx_play_at_level(0x17, 0, pan, sfx_attenuate_level(0x17, OBJECT(2).transform[SCENE_X]));
                        }
                        work->y += 4;
                        ROPE.y += 4;
                        SHIFT(-=);
                    } else {
                        pause = 13;
                        work->y = bottom;
                        ROPE.y = bottom;
                    }
                } else if (work->y <= top) {
                    work->y = top;
                    ROPE.y = top;
                    if (work->f18[0] != 2) {
                        BLOCK(1) = block_y;
                        OBJECT(2).transform[SCENE_Y] = OBJECT(2).origin_y;
                    } else {
                        BLOCK(1) = block_y;
                        OBJECT(2).transform[SCENE_Y] = OBJECT(2).origin_y;
                        BLOCK(3) = block_y;
                        OBJECT(4).transform[SCENE_Y] = OBJECT(4).origin_y;
                    }
                    pause = 0;
                    ROPE.f14 &= ~0x2000;
                } else if (pause == 0) {
                    work->y -= 8;
                    ROPE.y -= 8;
                    SHIFT(+=);
                    ROPE.f14 &= ~0x2000;
                } else {
                    pause--;
                }
                ROPE.f14 &= ~0x4000;
            }
            if (sway >= -0x3600 && sway <= 0x3600 && C->field660 == ROPE.x) {
                sway = 0;
            } else if (C->field670 > 0) {
                if (((C->field660 < ROPE.x + 6) & (sway > -0x3600)) && sway < 0) {
                    sway = 0;
                    C->field660 = ROPE.x;
                } else if (sway > 0) {
                    sway -= 0x8400;
                } else {
                    sway -= 0x1400;
                }
            } else {
                if (((C->field660 > ROPE.x - 6) & (sway < 0x3600)) && sway > 0) {
                    sway = 0;
                    C->field660 = ROPE.x;
                } else if (sway <= 0) {
                    sway += 0x8400;
                } else {
                    sway += 0x1400;
                }
            }
            PROJECT();
            TAIL();
            controller_wait(1);
        } else {
            C->field644->field678++;
            if (C->field644->field678 > 0x60)
                C->field644->field678 = 0x60;
            if (C->field69C & 0x100) {
                C->field644->field69C = 0x100;
                if (C->field668 > C->field66C)
                    C->field668 = C->field66C;
            }
            work->f14 &= ~0x4000;
            ROPE.f14 &= ~0x4000;
            if (work->f14 & 0x8000) {
                ROPE.f14 |= 0x2000;
                if (work->y < bottom && !(C->field69C & 0x100)) {
                    if (work->y == top)
                        sfx_play_panned(0x17, 0, sfx_pan_at_world_x(OBJECT(2).transform[SCENE_X]));
                    work->y += 4;
                    ROPE.y += 4;
                    SHIFT(-=);
                } else {
                    ROPE.f14 |= 0x2000;
                    pause = 13;
                    if (!(C->field69C & 0x100)) {
                        work->y = bottom;
                        ROPE.y = bottom;
                    }
                }
            }
            ANCHOR();
            sway = 0;
            C->field65C = 0;
            C->field660 = C->field660;
            if (C->field660 != ROPE.x) {
                sway = -0x3400;
                if (C->field670 <= 0)
                    sway = 0x6400;
            }
            PROJECT();
            if (ROPE.points[ROPE.count - 1].dy + 94 < work->points[1].dy || C->field668 < 8) {
                C->field644->field6EC = 12;
                C->field644->actor->field14 = C->field65C >> 1;
                C->field644->field6B2 = 1;
                install_action(C->field644, func_80025230);
                C->field644->field6B0 = 0;
                C->field644->field644 = 0;
                C->field644 = 0;
                controller_wait(1);
                continue;
            }
            C->field644->actor->field38 = C->field644->actor->x;
            C->field644->actor->x = (ROPE.x + ROPE.points[0].dx) << 8;
            if (C->field644->companion)
                C->field644->companion->x = ((C->field668 * out.x >> 17) + ROPE.x + ROPE.points[0].dx) << 8;
            TAIL();
            C->field644->actor->field3C = C->field644->actor->y;
            if (C->field69C & 0x100) {
                C->field69C = 0;
                C->field644->actor->y = C->field644->floor_y;
                C->field644->actor->z = ROPE.z << 8;
            } else {
                C->field644->actor->y = C->field664 << 8;
                C->field644->actor->z = ROPE.z << 8;
            }
            C->field644->actor->fieldDC = 0;
            C->field644->actor->fieldB0 = C->field644->actor->fieldAE = 0;
            C->field644->actor->fieldAC = 0x1000;
            if (C->field644->companion)
                C->field644->companion->y = C->field664 << 8;
            C->field644->args[5] = C->field664 << 8;
            C->field644->actor->step = 0;
            C->field644->actor->field14 = 0;
            C->field644->actor->phase = 0;
            controller_wait(1);
        }
    }
}
