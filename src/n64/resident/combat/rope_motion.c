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
extern void fighter_fall_process(void);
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
#define BLOCK(n) scene_blocks[work->parts[n]].y
#define OBJECT(n) scene_objects[work->parts[n]]

#define SHIFT(op) \
    if (work->parts[0] != 2) { \
        BLOCK(1) op 15; \
        OBJECT(2).transform[SCENE_Y] op 15; \
    } else { \
        BLOCK(1) op 15; \
        OBJECT(2).transform[SCENE_Y] op 15; \
        BLOCK(3) op 15; \
        OBJECT(4).transform[SCENE_Y] op 15; \
    }

#define PROJECT() \
    C->rope_sway = sway; \
    C->rope_direction_x = C->rope_grip_x - ROPE.x; \
    C->rope_direction_y = C->rope_grip_y - ROPE.y; \
    in.x = C->rope_direction_x; \
    in.y = C->rope_direction_y; \
    in.z = 0; \
    vector_normalize_xy(&in.x, &out.x); \
    out.x = 0; \
    C->rope_direction_x = 0; \
    C->rope_direction_y = out.y; \
    work->points[1].dx = C->rope_distance * out.x >> 17; \
    work->points[1].dy = C->rope_distance * out.y >> 17; \
    work->points[1].dz = ROPE.points[0].dz; \
    C->rope_grip_x = (C->rope_distance * out.x >> 17) + ROPE.x + ROPE.points[0].dx; \
    C->rope_grip_y = (C->rope_distance * out.y >> 17) + ROPE.y + ROPE.points[0].dy;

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
    ACTOR->palette_active = field_80290A00[palette].active;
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
    if (work->flags & 0x8000)
        block_y = BLOCK(1);
    C->field680 = index;
    C->rope_partner = 0;

    for (;;) {
        if (work->active == 0) {
            controller_wait(2);
            continue;
        }
        if (C->rope_partner == 0) {
            ANCHOR();
            sway = 0;
            C->rope_sway = 0;
            C->rope_grip_x = C->rope_grip_x;
            if (work->flags & 0x8000) {
                if (ROPE.flags & 0x4000) {
                    ROPE.flags |= 0x2000;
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
                    if (work->parts[0] != 2) {
                        BLOCK(1) = block_y;
                        OBJECT(2).transform[SCENE_Y] = OBJECT(2).origin_y;
                    } else {
                        BLOCK(1) = block_y;
                        OBJECT(2).transform[SCENE_Y] = OBJECT(2).origin_y;
                        BLOCK(3) = block_y;
                        OBJECT(4).transform[SCENE_Y] = OBJECT(4).origin_y;
                    }
                    pause = 0;
                    ROPE.flags &= ~0x2000;
                } else if (pause == 0) {
                    work->y -= 8;
                    ROPE.y -= 8;
                    SHIFT(+=);
                    ROPE.flags &= ~0x2000;
                } else {
                    pause--;
                }
                ROPE.flags &= ~0x4000;
            }
            if (sway >= -0x3600 && sway <= 0x3600 && C->rope_grip_x == ROPE.x) {
                sway = 0;
            } else if (C->rope_direction_x > 0) {
                if (((C->rope_grip_x < ROPE.x + 6) & (sway > -0x3600)) && sway < 0) {
                    sway = 0;
                    C->rope_grip_x = ROPE.x;
                } else if (sway > 0) {
                    sway -= 0x8400;
                } else {
                    sway -= 0x1400;
                }
            } else {
                if (((C->rope_grip_x > ROPE.x - 6) & (sway < 0x3600)) && sway > 0) {
                    sway = 0;
                    C->rope_grip_x = ROPE.x;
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
            C->rope_partner->sway_energy++;
            if (C->rope_partner->sway_energy > 0x60)
                C->rope_partner->sway_energy = 0x60;
            if (C->field69C & 0x100) {
                C->rope_partner->field69C = 0x100;
                if (C->rope_distance > C->previous_rope_distance)
                    C->rope_distance = C->previous_rope_distance;
            }
            work->flags &= ~0x4000;
            ROPE.flags &= ~0x4000;
            if (work->flags & 0x8000) {
                ROPE.flags |= 0x2000;
                if (work->y < bottom && !(C->field69C & 0x100)) {
                    if (work->y == top)
                        sfx_play_panned(0x17, 0, sfx_pan_at_world_x(OBJECT(2).transform[SCENE_X]));
                    work->y += 4;
                    ROPE.y += 4;
                    SHIFT(-=);
                } else {
                    ROPE.flags |= 0x2000;
                    pause = 13;
                    if (!(C->field69C & 0x100)) {
                        work->y = bottom;
                        ROPE.y = bottom;
                    }
                }
            }
            ANCHOR();
            sway = 0;
            C->rope_sway = 0;
            C->rope_grip_x = C->rope_grip_x;
            if (C->rope_grip_x != ROPE.x) {
                sway = -0x3400;
                if (C->rope_direction_x <= 0)
                    sway = 0x6400;
            }
            PROJECT();
            if (ROPE.points[ROPE.count - 1].dy + 94 < work->points[1].dy || C->rope_distance < 8) {
                C->rope_partner->rope_cooldown = 12;
                C->rope_partner->actor->velocity_x = C->rope_sway >> 1;
                C->rope_partner->airborne_ticks = 1;
                install_action(C->rope_partner, fighter_fall_process);
                C->rope_partner->rope_attached = 0;
                C->rope_partner->rope_partner = 0;
                C->rope_partner = 0;
                controller_wait(1);
                continue;
            }
            C->rope_partner->actor->previous_x = C->rope_partner->actor->x;
            C->rope_partner->actor->x = (ROPE.x + ROPE.points[0].dx) << 8;
            if (C->rope_partner->companion)
                C->rope_partner->companion->x = ((C->rope_distance * out.x >> 17) + ROPE.x + ROPE.points[0].dx) << 8;
            TAIL();
            C->rope_partner->actor->previous_y = C->rope_partner->actor->y;
            if (C->field69C & 0x100) {
                C->field69C = 0;
                C->rope_partner->actor->y = C->rope_partner->floor_y;
                C->rope_partner->actor->z = ROPE.z << 8;
            } else {
                C->rope_partner->actor->y = C->rope_grip_y << 8;
                C->rope_partner->actor->z = ROPE.z << 8;
            }
            C->rope_partner->actor->path_id = 0;
            C->rope_partner->actor->heading_z = C->rope_partner->actor->yaw = 0;
            C->rope_partner->actor->heading_x = 0x1000;
            if (C->rope_partner->companion)
                C->rope_partner->companion->y = C->rope_grip_y << 8;
            C->rope_partner->args[5] = C->rope_grip_y << 8;
            C->rope_partner->actor->acceleration_y = 0;
            C->rope_partner->actor->velocity_x = 0;
            C->rope_partner->actor->velocity_y = 0;
            controller_wait(1);
        }
    }
}
