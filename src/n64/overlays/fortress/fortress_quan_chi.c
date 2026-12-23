/* Quan Chi encounter. */
#include "contact_bounds.h"
#include "encounter_pose.h"
#include "actors.h"
#include "action_calls.h"

extern EncounterPose *fortress_boss_pose;
extern Actor *encounter_actor;
extern void controller_wait(int ticks);
extern void controller_exit_current(void);
extern Controller *second_fighter;
extern Actor *second_fighter_actor;
extern void fortress_lock_idle_player(void);
extern void fortress_stand_reaction(void);
extern void fortress_run_mirror_attacker(void);

void fortress_push_player_from_boss(void)
{
    int d;
    while (!encounter_actor->z) {
        int limit = 0xC800;
        d = player_actor->x - encounter_actor->x;
        if (d >= 0) {
            if (d < limit) {
                player_actor->previous_x = player_actor->x;
                player_actor->velocity_x = 0;
                player_actor->x += 0xA00;
                goto next;
            }
        }
        if (d <= 0) {
            if (d > -0xC800) {
                player_actor->previous_x = player_actor->x;
                player_actor->velocity_x = 0;
                player_actor->x -= 0xA00;
            }
        }
    next:
        controller_wait(2);
    }
    controller_exit_current();
}

int fortress_test_boss_hit(EncounterRegion *region)
{
    u32 dx;
    int x, fx;
    dx = POSE_OFFSET(fortress_boss_pose[region->part].x, *(short *)&encounter_actor->scale);
    fx = encounter_actor->x;
    if (!(encounter_actor->render & 0x10))
        x = (int)(fx - dx) >> 8;
    else
        x = (int)(dx + fx) >> 8;
    return player_overlaps_encounter_region(region, x,
        (int)(POSE_OFFSET(fortress_boss_pose[region->part].y, *(short *)&encounter_actor->scale) + encounter_actor->y) >> 8);
}

void fortress_watch_quan_chi_health(void)
{
    int i;
    Controller *c;

    for (;;) {
        for (i = 0; i < 4; i++) {
            c = controller_find_masked(i + 2, 0xFFFF);
            if (c && c->actor->kind == 0x1B && c->health < 0x5A) {
                controller_clone_alloc(0x15, fortress_lock_idle_player);
                c->actor->flags |= 0x100;
                do {
                    controller_wait(1);
                } while (c->action == 0x503 || c->action == 0x507 || c->action == 0x50B);
                actor_install_reaction((int)fortress_stand_reaction, c);
                second_fighter = g_current_controller;
                second_fighter_actor = g_current_controller->actor;
                controller_clone_alloc(0x15, fortress_run_mirror_attacker)->field680 = (u32)c;
                controller_exit_current();
            }
        }
        controller_wait(1);
    }
}
