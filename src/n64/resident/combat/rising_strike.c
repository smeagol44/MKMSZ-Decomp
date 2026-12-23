#include "effect_spawn.h"
#include "action_calls.h"
extern int *strike_lists_by_kind[];
extern u16 strike_query(int a, u16 b);
extern void animation_skip_phase(void);
extern void player_show_paired_overlay_effects(void);
extern void enemy_rising_strike_splash(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void texture_release(int id);

void enemy_rising_strike_process(void)
{
    int texture;
    Controller *parent = (Controller *)g_current_controller->arg0;
    int i;
    int hit = 0;

    /* The parent passes its controller through arg0 before the clone. */
    g_current_controller->arg0 = g_player_controller->actor->x;
    g_current_controller->arg1 = (struct Pickup *)g_current_controller->actor->y;
    g_current_controller->args[0] = g_player_controller->actor->z - 0x100u;
    spawn_effect_from_args(g_current_controller->actor->kind, 0xC, 0x6E, 0x5A, 0x7E, &texture, 0x35EC0);
    g_current_controller->actor->acceleration_y = 0x7851;
    player_show_paired_overlay_effects();
    sfx_play_panned(0xEF, 0, sfx_pan_from_view());
    animation_select_stream(1U, 0xC);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    for (i = 0; i < 6; i++) {
        if (((!hit) & (i >= 3)) &&
            strike_query(strike_lists_by_kind[g_current_controller->actor->kind][0x12], 0) == 0x8000) {
            hit = 1;
            enemy_rising_strike_splash();
            parent->arg1 = (struct Pickup *)1;
            texture_release(texture);
            actor_list_remove(g_current_controller->actor, &active_actors);
            controller_exit_current();
        }
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(4);
    }
    i = 0;
    if (hit == 0) {
        animation_select_stream(1U, 0xC);
        animation_skip_phase();
        g_current_controller->actor->y -= 0x1E00u;
        do {
            g_current_controller->actor->acceleration_y = 0x7851;
            g_current_controller->actor->velocity_y = 0xFFF4B852;
            if (!hit &&
                strike_query(strike_lists_by_kind[g_current_controller->actor->kind][0x12], 0) == 0x8000) {
                hit = 1;
                enemy_rising_strike_splash();
                parent->arg1 = (struct Pickup *)1;
                texture_release(texture);
                actor_list_remove(g_current_controller->actor, &active_actors);
                controller_exit_current();
            }
            i++;
            controller_wait(1);
        } while (i < 60);
    }
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
