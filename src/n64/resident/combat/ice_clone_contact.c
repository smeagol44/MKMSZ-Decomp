#include "action_calls.h"
#include "target_access.h"

extern u16 strike_was_blocked;
extern byte input_map_empty[];
extern void reaction_freeze_by_clone(void), emit_particles_at_snapshot(void);
extern int actor_top_fixed(Actor *), actor_bottom_fixed(Actor *);
extern int actor_left_fixed(Actor *), actor_right_fixed(Actor *);

/* Ice Clone. Check controller classes 2 through 5 in order. The two
 * existing callers consume the low half of the return value. */
int special_ice_clone_test_contact(void)
{
    int top, bottom;
    register int left __asm__("$21"), right __asm__("$19");
    register int enemy_top __asm__("$22"), enemy_left __asm__("$23");
    /* GCC 2.7.2 spills the pair at SP+10 and SP+14. Only edge is read. */
    union {
        struct { int bottom, right; } edge;
        long long pair;
    } bounds;
    int kind;
    short i = 0;
    Controller *target;
    Controller *child, *owner;

    strike_was_blocked = 0;
    top = actor_top_fixed(g_current_controller->actor);
    bottom = actor_bottom_fixed(g_current_controller->actor);
    left = actor_left_fixed(g_current_controller->actor);
    right = actor_right_fixed(g_current_controller->actor);
    bottom += bottom - top;
    __asm__ __volatile__("" : : "r"(bottom));
    /* Expand right first. The left correction uses the enlarged width. */
    right += (right - left) / 3;
    left -= (right - left) / 3;

    for (; i < 4; i++) {
        target = controller_find_masked(i + 2, 0xFFFF);
        if (!target || target->action == 0x502 || !target->health)
            continue;
        enemy_top = actor_top_fixed(target->actor);
        bounds.edge.bottom = actor_bottom_fixed(target->actor);
        enemy_left = actor_left_fixed(target->actor);
        bounds.edge.right = actor_right_fixed(target->actor);
        if (bounds.edge.right < left) continue;
        if (bounds.edge.bottom < top) continue;
        if (right < enemy_left) continue;
        if (bottom < enemy_top) continue;

        /* Retain the successful bounds through the four inclusive tests. */
        __asm__("" : : "r"(enemy_top), "r"(enemy_left));
        __asm__ __volatile__("" : : "r"(bounds.edge.bottom));
        kind = target->actor->kind;
        if ((kind != 12) & (kind != 29)) {
            g_player_controller->opponent_actor = target->actor;
            g_player_controller->opponent = target;
            actor_set_input_map(g_current_controller->opponent_actor, (int)input_map_empty);
            actor_install_reaction((int)reaction_freeze_by_clone, target);
        }
        if (target->actor->kind == 12) {
            gameplay_sfx_wrapper(0x145, 0, sfx_pan_from_view());
            child = controller_clone_alloc(0x28, emit_particles_at_snapshot);
            owner = g_current_controller;
            /* Even a failed allocation reaches these three guest stores. */
            TARGET_AT(u32, child, 0x680) = 8;
            TARGET_AT(int, child, 0x688) = -0xA00;
            TARGET_AT(Controller *, child, 0x684) = owner;
        }
        return 0x8000;
    }
    return 0x4000;
}
