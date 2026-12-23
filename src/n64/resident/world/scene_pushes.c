#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"
extern short field_800C11BE, field_802C1AB0, field_802E8298;
extern Controller *prison_bridge_boss;
extern Actor *encounter_actor;
extern int actor_faces_player(void);
extern signed char sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int), prison_bridge_boss_apply_damage(int);
extern void prison_bridge_boss_guard_above(short), prison_bridge_boss_mirror(void), prison_bridge_boss_run(void);
extern int boss_min_x, boss_max_x, prison_bridge_boss_file;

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
        prison_bridge_boss->action = 0x503;
        if (prison_bridge_boss->arg0 > 0) step = -0x6AA;
        gameplay_sfx_wrapper(0x14, 0, sfx_pan_at_fixed_x(encounter_actor->x));
        gameplay_sfx_wrapper(0x209, 0, sfx_pan_at_fixed_x(encounter_actor->x));
        scene_select_pose_stream(prison_bridge_boss_file, 6);
        prison_bridge_boss_pose->frame = 0;
        stream = g_current_controller->stream;
        do {
            frame = encounter_pose_step_forward();
            if (frame < 11) {
                int x = encounter_actor->x + step;
                if (boss_min_x - 0xDC00 < x && x < boss_max_x + 0xDC00)
                    encounter_actor->x = x;
            }
            controller_wait(2);
            word = *(u32 *)(stream + 4);
        } while (frame < (int)SWAP32(word) - 1);
    }
    RESUME_WITH_TARGET(prison_bridge_boss_run);
}

extern Controller *earth_boss;
extern u16 health_by_kind[];
extern short field_802C184C;
extern int earth_boss_file;
extern void earth_boss_mirror(void), earth_boss_stand(void), earth_boss_approach(void), earth_boss_decide(void);

void earth_boss_run(void)
{
    earth_boss_stand();
    if ((u16)actor_faces_player() == 0x4000) {
        register int action __asm__("$2") = 0x300;
        g_current_controller->action = action;
        scene_select_pose_stream(earth_boss_file, 3);
        earth_boss_pose->frame = 0;
        if ((short)health_by_kind[encounter_actor->kind] >> 1 < (short)earth_boss->health)
            field_802C184C = 0;
        if (!encounter_play_turn()) earth_boss_mirror();
        RESUME_WITH_TARGET(earth_boss_run);
    }
    while (earth_boss->args[0] || g_player_controller->action == 0x502) {
        encounter_pose_step_forward();
        earth_boss->args[0]--;
        controller_wait(4);
    }
    earth_boss_approach();
    earth_boss_decide();
    RESUME_WITH_TARGET(earth_boss_run);
}

extern int earth_boss_active;
extern int actor_bottom_fixed(Actor *);
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SCENE_FLOOR() ((((earth_boss_pose[1].y * 0xE0 >> 8 << 8) + encounter_actor->y) >> 8) + 0xC4)

void earth_boss_push_player_out(void)
{
    int dx;
    u16 action;
    while (earth_boss_active) {
        dx = encounter_actor->x - player_actor->x;
        if (earth_boss->action == 0x700 && g_player_controller->airborne_ticks && ABS(dx) < 30000) {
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
