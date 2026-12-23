#include "action_calls.h"
#include "damage.h"
#include "target_access.h"
#include "earth_regions.h"

extern int actor_bottom_fixed(Actor *);
extern void earth_rope_hit_reaction(void);
extern void actor_release_attachment(Controller *);
extern void hit_blood_start(void);
extern void player_fall_transition(void);

#define SELF g_current_controller
#define X (player_actor->x >> 8)
#define REGION scene_objects[*cursor]
#define DISTANCE(a, b) ((a) - (b) >= 0 ? (a) - (b) : (b) - (a))

void earth_cycle_wall_spikes(void)
{
    short damage;
    int id, i, y, bottom, step;
    short *ids, *index, *cursor;
    Controller *child, *target;
    Actor *player;

    /* Class 0x53 receives a zero-terminated list and a startup delay.
     * The first vertex is reset even on the low-difficulty exit. */
    ids = (short *)SELF->args[6];
    SELF->actor = player_actor;
    id = *ids;
    index = scene_objects[id].index;
    field_800BF28C[id][*index].x = 0x2A;
    if (difficulty < 3)
        controller_exit_current();
    if (SELF->args[7])
        controller_wait((u16)SELF->args[7]);
    for (;;) {
        index = scene_objects[id].index;
        step = 48;
        for (i = 0; i < 3; i++) {
            field_800BF28C[id][*index].x += step;
            controller_wait(1);
        }
        damage = ((difficulty + 2) * 13) >> 2;
        /* On the first qualifying hit the damage word is cleared, even
         * if damage was blocked. The scan and exposure both end. */
        for (i = 0; (damage != 0) & (i < 60); i++) {
            if (damage) {
                cursor = ids;
                do {
                    short region = *cursor;
                    if (!region)
                        break;
                    y = scene_objects[region].y;
                    bottom = (actor_bottom_fixed(player_actor) >> 8) - player_actor->body_height * 2;
                    if (g_player_controller->rope_attached && (u32)(bottom - y - 22) < 205 &&
                        DISTANCE(REGION.x, X) < 500 &&
                        ((REGION.x < X && !(player_actor->render & 0x10)) ||
                         (REGION.x > X && (player_actor->render & 0x10)))) {
                        controller_apply_damage(g_player_controller, (u16 *)&damage);
                        damage = 0;
                        gameplay_sfx_wrapper(0xA3, 0, sfx_pan_from_view());
                        SELF->stream = (byte *)((player_actor->render & 0x10) ? 0x4000 : 0x8000);
                        SELF->args[6] = player_actor->x;
                        SELF->args[7] = (u32)(y + 216) << 8;
                        SELF->arg0 = player_actor->z;
                        child = controller_clone_alloc(0x15, hit_blood_start);
                        player = player_actor;
                        target = g_player_controller;
                        /* Even exhaustion issues the write before the
                         * test that selects the player's next action. */
                        TARGET_AT(Actor *, child, 0x6E0) = player;
                        if (!target->health) {
                            actor_release_attachment(target);
                            player_actor->acceleration_y = 0x7851;
                            player_actor->velocity_y = 0;
                            g_player_controller->args[6] = -1;
                            g_player_controller->saved_entry = player_fall_transition;
                            install_action(g_player_controller, player_fall_transition);
                            controller_exit_current();
                        }
                        g_player_controller->saved_entry = earth_rope_hit_reaction;
                        install_action(g_player_controller, earth_rope_hit_reaction);
                    }
                    cursor++;
                } while (damage);
            }
            controller_wait(1);
        }
        for (i = 0; i < 9; i++) {
            field_800BF28C[id][*index].x -= 16;
            controller_wait(1);
        }
        controller_wait(150);
    }
}
