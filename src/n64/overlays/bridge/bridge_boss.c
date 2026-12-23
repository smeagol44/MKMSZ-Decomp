/* Bridge: boss encounter. */
#include "contact_bounds.h"
#include "encounter_pose.h"
#include "damage.h"
#include "action_calls.h"
#include "actors.h"

extern Actor *encounter_actor;
extern Actor *bridge_boss_actor;
extern int bridge_boss_file;
extern EncounterRegion bridge_802F2138;
extern void reaction_hazard_high_launch(void);
extern int sfx_pan_at_fixed_x(int);
extern void scene_select_pose_stream(int, int);
extern Controller *bridge_boss;
extern byte D_802F2172;
extern byte D_802F220C;
extern int random_uniform(int);
extern void bridge_boss_approach(void);
extern void bridge_boss_beam(void);
extern void bridge_boss_uppercut(void);
extern void bridge_boss_shove(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern byte bridge_boss_active;
extern int actor_faces_player(void);
extern void scene_play_poses_backward(void);
extern void controller_wait(int);

void bridge_boss_stand(void)
{
    Controller *c;
    if (g_current_controller->action == 0x305 && (u16)actor_faces_player() == 0x8000) {
        scene_select_pose_stream(bridge_boss_file, 1);
        bridge_boss_pose->frame = 6;
        scene_play_poses_backward();
    }
    c = g_current_controller;
    if (c->action != 0x303) {
        bridge_boss_pose->frame = 0;
        c->action = 0x303;
        scene_select_pose_stream(bridge_boss_file, 0);
        return;
    }
    encounter_pose_step_forward();
    controller_wait(2);
}

void bridge_boss_mirror(void)
{
    Actor *a = bridge_boss_actor;
    a->yaw ^= 0x800;
    a->render ^= 0x10;
    if (a->render & 0x10)
        player_actor->draw_priority = 0x3C;
    else
        player_actor->draw_priority = 0x32;
    bridge_boss->arg0 = -bridge_boss->arg0;
}

void bridge_boss_push_player_out(void)
{
    int d;
    while (bridge_boss_active) {
        d = bridge_boss_actor->x - player_actor->x;
        if (ABS(d) < 0x5DC0 &&
            (g_player_controller->action != 0x210) & (g_player_controller->action != 0x503)) {
            if (d > 0) {
                player_actor->x -= 0x7D00;
                player_actor->x += d;
            } else {
                player_actor->x += 0x7D00;
                player_actor->x += d;
            }
            player_actor->velocity_x = 0;
        }
        controller_wait(2);
    }
    controller_exit_current();
}

void bridge_boss_shove(void)
{
    u16 damage;
    int triggered = 0, frame;
    u32 *stream, word;
    damage = 16;
    gameplay_sfx_wrapper(0x227, 0, (signed char)sfx_pan_at_fixed_x(bridge_boss_actor->x));
    scene_select_pose_stream(bridge_boss_file, 6);
    stream = (u32 *)g_current_controller->stream;
    bridge_boss_pose->frame = 0;
    do {
        frame = encounter_pose_step_forward();
        if (((!triggered) & (frame >= 5)) && frame < 9 &&
            bridge_test_pose_region(&bridge_802F2138, 0) == 0x8000) {
            controller_apply_damage(g_player_controller, &damage);
            triggered = 1;
            g_player_controller->args[6] = bridge_boss_actor->x;
            g_player_controller->saved_entry = reaction_hazard_high_launch;
            actor_install_reaction((int)reaction_hazard_high_launch, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}

void bridge_boss_choose_attack(void)
{
    int d, dist, r;
    if (g_player_controller->action == 0x502)
        return;
    d = player_actor->x - bridge_boss_actor->x;
    if (d < 0)
        d = bridge_boss_actor->x - player_actor->x;
    dist = d >> 8;
    r = random_uniform(1000);
    if (dist > 0x50 && (short)bridge_boss->health < 25 && ++D_802F2172 >= 4) {
        D_802F2172 = 0;
        bridge_boss->args[2] = 1;
        bridge_boss_approach();
        bridge_boss_choose_attack();
    }
    if (dist > 0xBE && !D_802F220C)
        bridge_boss_beam();
    else if (r >= 0x1F5)
        bridge_boss_uppercut();
    else
        bridge_boss_shove();
    D_802F220C = 0;
}

int bridge_test_pose_region(EncounterRegion *region, short force)
{
    Actor *saved = encounter_actor;
    Actor *a = bridge_boss_actor;
    encounter_actor = a;
    if (force != 0 || g_player_controller->action != 0x503) {
        u32 off = POSE_OFFSET(bridge_boss_pose[region->part].x, 0x80);
        int ax = a->x;
        int x, result;
        if (!(a->render & 0x10))
            x = (int)(ax - off) >> 8;
        else
            x = (int)(off + ax) >> 8;
        result = player_overlaps_encounter_region(region, x,
            (int)(POSE_OFFSET(bridge_boss_pose[region->part].y, 0x80) + bridge_boss_actor->y) >> 8);
        encounter_actor = saved;
        return result;
    }
    encounter_actor = saved;
    return 0x4000;
}
