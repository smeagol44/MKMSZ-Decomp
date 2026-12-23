#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"
extern short field_800C11BE, field_802C1AB0, field_802E8298;
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int), prison_bridge_boss_apply_damage(int);
extern void prison_bridge_boss_guard_above(short), prison_bridge_boss_mirror(void), earth_boss_turn(void);
extern int field_800BF358, field_802C1928, field_802C1AB8;

/* Stream words here are little-endian. */
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))

void prison_bridge_boss_heavy_hit(void)
{
    short state = field_800C11BE;
    int step = 0x6AA;
    if (state == -1) {
        field_800C11BE = 0;
        field_802E8298 = 1;
    }
    if (state == -2) field_800C11BE = 0;
    if (field_800C11BE) {
        prison_bridge_boss_guard_above(state);
    } else {
        byte *stream;
        int frame;
        u32 word;
        field_800C11BE++;
        if (state != -1) {
            field_802E8298 = 0;
            field_802C1AB0 = 0;
        }
        if (state >= 0) prison_bridge_boss_apply_damage(7);
        if ((u16)actor_faces_player() == 0x4000) prison_bridge_boss_mirror();
        field_800C11DC->action = 0x503;
        if (field_800C11DC->arg0 > 0) step = -0x6AA;
        gameplay_sfx_wrapper(0x14, 0, sfx_pan_at_fixed_x(field_802C1900->x));
        gameplay_sfx_wrapper(0x209, 0, sfx_pan_at_fixed_x(field_802C1900->x));
        scene_select_pose_stream(field_802C1AB8, 6);
        field_802ECD70->frame = 0;
        stream = g_current_controller->stream;
        do {
            frame = encounter_pose_step_forward();
            if (frame < 11) {
                int x = field_802C1900->x + step;
                if (field_800BF358 - 0xDC00 < x && x < field_802C1928 + 0xDC00)
                    field_802C1900->x = x;
            }
            controller_wait(2);
            word = *(u32 *)(stream + 4);
        } while (frame < (int)SWAP32(word) - 1);
    }
    RESUME_WITH_TARGET(earth_boss_turn);
}

extern Controller *field_800C11CC;
extern u16 field_800A5F54[];
extern short field_802C184C;
extern int field_802E829C;
extern void earth_boss_mirror(void), earth_boss_stand(void), earth_boss_approach(void), earth_boss_decide(void);

void earth_boss_run(void)
{
    earth_boss_stand();
    if ((u16)actor_faces_player() == 0x4000) {
        register int action __asm__("$2") = 0x300;
        g_current_controller->action = action;
        scene_select_pose_stream(field_802E829C, 3);
        field_8010BCA0->frame = 0;
        if ((short)field_800A5F54[field_802C1900->kind] >> 1 < (short)field_800C11CC->health)
            field_802C184C = 0;
        if (!encounter_play_turn()) earth_boss_mirror();
        RESUME_WITH_TARGET(earth_boss_run);
    }
    while (field_800C11CC->args[0] || g_player_controller->action == 0x502) {
        encounter_pose_step_forward();
        field_800C11CC->args[0]--;
        controller_wait(4);
    }
    earth_boss_approach();
    earth_boss_decide();
    RESUME_WITH_TARGET(earth_boss_run);
}

extern int field_8009A8D8;
extern int actor_bottom_fixed(Actor *);
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SCENE_FLOOR() ((((field_8010BCA0[1].y * 0xE0 >> 8 << 8) + field_802C1900->y) >> 8) + 0xC4)

void earth_boss_push_player_out(void)
{
    int dx;
    u16 action;
    while (field_8009A8D8) {
        dx = field_802C1900->x - player_actor->x;
        if (field_800C11CC->action == 0x700 && g_player_controller->airborne_ticks && ABS(dx) < 30000) {
            if (actor_bottom_fixed(player_actor) >> 8 >= SCENE_FLOOR()) {
                if (dx > 0)
                    player_actor->x -= 30000 - dx;
                else
                    player_actor->x += 30000 + dx;
                player_actor->velocity_x = 0;
            }
        } else if (ABS(dx) < 24000) {
            action = g_player_controller->action;
            if ((action != 0x210) & (action != 0x215) && action != 0x503 &&
                actor_bottom_fixed(player_actor) >> 8 >= SCENE_FLOOR()) {
                if (dx > 0)
                    player_actor->x -= 24000 - dx;
                else
                    player_actor->x += 24000 + dx;
                player_actor->velocity_x = 0;
            }
        }
        controller_wait(2);
    }
    controller_exit_current();
}
