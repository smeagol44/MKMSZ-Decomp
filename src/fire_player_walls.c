#include "action_calls.h"
#include "stage_sound.h"
#include "fire_wall.h"
#include "target_access.h"

extern int actor_bottom_fixed(Actor *a);
extern int actor_top_fixed(Actor *a);
extern byte field_8009F988[];
extern int func_8002E1FC(Controller *c, u16 *damage);
extern void reaction_delayed_stumble(void);
extern void reaction_airborne_launch(void);
extern void func_80064D78(int slot);
extern int func_80064E90(int slot);
extern byte field_800C2458[];

#define WALL_INDEX field_802F10D0[i]
#define WALL field_802E729C[WALL_INDEX]

#define PLAYER_HIT(target) \
    if ((box_left + 0x18) < WALL.x) { \
        player_actor->render &= 0xFFEF; \
        func_8002E1FC(g_player_controller, &damage); \
        actor_set_input_map(g_player_controller->actor, (int) field_8009F988); \
        actor_install_reaction((int)target, g_player_controller); \
    } else { \
        player_actor->render |= 0x10; \
        func_8002E1FC(g_player_controller, &damage); \
        actor_set_input_map(g_player_controller->actor, (int) field_8009F988); \
        actor_install_reaction((int)target, g_player_controller); \
    }

void fire_scan_player_walls(void)
{
    /* Repeated stack reads appear in all seven iterations. */
    volatile int box_left, box_right, box_top, box_bottom;
    volatile int wall_left, wall_right, wall_top, wall_bottom;
    volatile int i, distance, nearest;
    int unused; /* Preserve the gap before the message. */
    StageSound sound;
    /* The damage helper can reduce this value in place across hits. */
    u16 damage = 12;

    for (;;) {
        box_left = player_actor->x - 0x1800u;
        box_right = player_actor->x + 0x1800u;
        box_top = actor_top_fixed(player_actor) - ((u32)player_actor->fieldD8 << 9);
        box_bottom = actor_bottom_fixed(player_actor) - ((u32)player_actor->fieldD8 << 9);
        box_left >>= 8;
        box_right >>= 8;
        box_top >>= 8;
        box_bottom >>= 8;
        nearest = 28000;
        for (i = 0; i < 7; i++) {
            field_800C2458[WALL_INDEX] = 1;
            wall_left = WALL.x - 42;
            wall_right = WALL.x + 42;
            wall_top = WALL.y - 42;
            wall_bottom = WALL.y;
            distance = wall_left - box_left < 0 ? box_left - wall_left : wall_left - box_left;
            if (distance < nearest) nearest = distance;
            if (box_right >= wall_left && box_left <= wall_right &&
                box_bottom >= wall_top && box_top <= wall_bottom &&
                g_player_controller->field654 != 0) {
                field_800C2458[WALL_INDEX] = 0;
                if ((box_bottom >= wall_bottom && box_top <= wall_top) ||
                    box_top > wall_bottom) {
                    PLAYER_HIT(reaction_delayed_stumble);
                } else {
                    PLAYER_HIT(reaction_airborne_launch);
                }
                gameplay_sfx_wrapper(0x146, 0, 0x40);
                g_current_controller->args[3] = 8;
                g_current_controller->args[2] = 0;
                g_current_controller->arg0 = (u32)wall_left << 8;
                g_current_controller->records = (struct Pickup *) ((u32)wall_right << 8);
                g_current_controller->args[0] = ((u32)wall_top << 8) + 0xD800;
                g_current_controller->args[1] = ((u32)wall_bottom << 8) + 0xD800;
                /* The store is in the wait delay slot, including on failure. */
                TARGET_DELAY_SLOT_AT(Actor *, controller_clone_alloc(0x35, spawn_contact_burst),
                                     0x6E0) = player_actor;
                controller_wait(0x3C);
            }
        }
        nearest >>= 4;
        if (nearest >= 128) nearest = 127;
        nearest = 127 - nearest;
        /* Carry the 20 bytes at sp+40 even if this is the first
         * positive update and status 3 bypasses sound setup. */
        __asm__ __volatile__("" : "=m"(sound));
        if (nearest > 0) {
            if (func_80064E90(0x17A) != 3)
                func_80064EC8(0x17A, 0x11, 0, &sound.params);
            sound.params.field4 = nearest;
            wess_queue_tag_update(0x11, &sound);
        } else if (func_80064E90(0x17A) == 3) {
            func_80064D78(0x17A);
        }
        controller_wait(2);
    }
}
