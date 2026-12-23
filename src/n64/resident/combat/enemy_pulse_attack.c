#include "action_calls.h"
#include "restart.h"

extern int *strike_lists_by_kind[];
extern u16 strike_was_blocked;
extern void enemy_select_band(void);
extern u16 strike_query(int a, u16 b);
extern void animation_skip_phase(void);
extern void player_react_to_pulse(void);
extern void enemy_pulse_inward_process(void);
extern void enemy_pulse_outward_process(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);

void enemy_pulse_attack(void)
{
    int hit = 0x4000;
    int pulse = 0;
    int tick = 0;
    Actor *actor = g_current_controller->actor;

    action_begin(actor);
    animation_select_stream(1, 8);
    animation_play_phase(4);
    sfx_play_panned(0x1C9, 0, sfx_pan_from_view());
    do {
        if (++pulse == 4) {
            controller_clone_alloc(0x800, enemy_pulse_outward_process);
            pulse = 0;
        }
        controller_wait(1);
        if (hit == 0x4000)
            hit = strike_query(strike_lists_by_kind[actor->kind][0x17], 0);
        if (hit == 0x8000 && strike_was_blocked == 0) {
            g_player_controller->field680 = (u32)g_current_controller;
            actor_install_reaction((int)player_react_to_pulse, g_player_controller);
            break;
        }
    } while (++tick < 30);

    animation_rate_init(3);
    pulse = 0;
    tick = 0;
    do {
        if (++pulse == 3) {
            controller_clone_alloc(0x800, enemy_pulse_inward_process);
            pulse = 0;
        }
        if (hit == 0x4000) {
            hit = strike_query(strike_lists_by_kind[actor->kind][0x17], 0);
            if (hit == 0x8000 && strike_was_blocked == 0) {
                g_player_controller->field680 = (u32)g_current_controller;
                actor_install_reaction((int)player_react_to_pulse, g_player_controller);
            }
        }
        animation_rate_advance();
        controller_wait(1);
    } while (++tick < 20);

    controller_wait(34);
    sfx_stop_descriptor(0x1C9);
    animation_select_second_phase(0x49);
    animation_skip_phase();
    animation_play_phase(4);
    if (hit == 0x8000 && strike_was_blocked == 0) {
        RESUME_WITH_TARGET(enemy_select_band);
    }
}
