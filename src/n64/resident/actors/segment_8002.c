/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern byte input_map_empty[];
extern void fighter_land_vertical_jump(void);
extern void actor_apply_normal_palette(void);
extern void monk_drop_weapon(Actor *);
extern void grunt_drop_weapon(Actor *);
extern byte input_map_vertical_jump[];
extern u32 field_800C1334;
extern u32 scene_actors;
extern u32 field_802C16C4;
extern void actor_list_sort_pass(u32 *);
extern void animation_run_variant_effect(void);

void fighter_fall_process(void)
{
    actor_set_input_map(g_current_controller->actor, (int) input_map_empty);
    actor_set_input_map(g_current_controller->actor, (int)input_map_vertical_jump);
    g_current_controller->action = 0x30A;
    g_current_controller->args[4] = 0;
    actor_apply_normal_palette();
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    if (g_current_controller->trait_flags & 0x10)
{
        actor_run_airborne_motion(g_current_controller->actor, 0xD, 0xD, 0x7851, 4, 0);
    } else {
        animation_select_stream(0U, 0x16);
        g_current_controller->stream += 4;
        animation_advance((byte *) g_current_controller->actor);
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0xD, 0xD, 0x7851, 4, -1);
        fighter_land_vertical_jump();
    }
    action_exit(g_current_controller->actor);
}

void actor_list_sort_all(void)
{
    actor_list_sort_pass(&scene_actors);
    actor_list_sort_pass(&field_800C1334);
    actor_list_sort_pass(&field_802C16C4);
}

void animation_spawn_variant_effect(void)
{
    controller_clone_alloc(0x100, animation_run_variant_effect);
}
