/* Excluded trial. See docs/campaigns/omega/12/omega12-contact.md for evidence and mismatches. */
#include "action_calls.h"
#include "target_access.h"
extern u16 field_802ECD88;
extern byte field_8009F988[];
extern void func_800557E0(void), emit_particles_at_snapshot(void);
extern int actor_top_fixed(Actor *), actor_bottom_fixed(Actor *);
extern int actor_left_fixed(Actor *), actor_right_fixed(Actor *);

int func_80059D6C(void)
{
    register int top __asm__("$20"), bottom __asm__("$18");
    register int left __asm__("$21"), right __asm__("$19");
    register int enemy_top __asm__("$22"), enemy_left __asm__("$23");
    int enemy_bottom, enemy_right;
    int y, kind;
    short i = 0;
    register Controller *target __asm__("$16");
    Controller *child, *owner;

    field_802ECD88 = 0;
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
        if (!target || target->action == 0x502 || !target->field654)
            continue;
        enemy_top = actor_top_fixed(target->actor);
        enemy_bottom = actor_bottom_fixed(target->actor);
        enemy_left = actor_left_fixed(target->actor);
        enemy_right = actor_right_fixed(target->actor);
        /* Stock spills the two bounds before the overlap tests. */
        __asm__("" : : "m"(enemy_bottom), "m"(enemy_right));
        if (enemy_right < left) continue;
        y = enemy_bottom;
        if (y < top) continue;
        if (right < enemy_left) continue;
        if (bottom < enemy_top) continue;

        __asm__("" : : "r"(enemy_top), "r"(enemy_left));
        __asm__ __volatile__("" : : "r"(y));
        kind = target->actor->field78;
        if ((kind != 12) & (kind != 29)) {
            g_player_controller->field63C = target->actor;
            g_player_controller->field640 = target;
            actor_set_input_map(g_current_controller->field63C, (int)field_8009F988);
            actor_install_reaction((int)func_800557E0, target);
        }
        if (target->actor->field78 == 12) {
            gameplay_sfx_wrapper(0x145, 0, func_80064FA4());
            child = controller_clone_alloc(0x28, emit_particles_at_snapshot);
            owner = g_current_controller;
            TARGET_AT(u32, child, 0x680) = 8;
            TARGET_AT(int, child, 0x688) = -0xA00;
            TARGET_AT(Controller *, child, 0x684) = owner;
        }
        return 0x8000;
    }
    return 0x4000;
}
