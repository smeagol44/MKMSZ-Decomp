#include "action_calls.h"
#include "restart.h"

extern int *field_800AF340[];
extern u16 field_802ECD88;
extern void enemy_select_band(void);
extern u16 strike_test_contact(int a, u16 b);
extern void animation_skip_phase(void);
extern void player_react_to_pulse(void);
extern void func_8004611C(void);
extern void func_8004621C(void);
extern void func_80064C18(int slot, int arg, int value);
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
    func_80064C18(0x1C9, 0, func_80064FA4());
    do {
        if (++pulse == 4) {
            controller_clone_alloc(0x800, func_8004621C);
            pulse = 0;
        }
        controller_wait(1);
        if (hit == 0x4000)
            hit = strike_test_contact(field_800AF340[actor->field78][0x17], 0);
        if (hit == 0x8000 && field_802ECD88 == 0) {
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
            controller_clone_alloc(0x800, func_8004611C);
            pulse = 0;
        }
        if (hit == 0x4000) {
            hit = strike_test_contact(field_800AF340[actor->field78][0x17], 0);
            if (hit == 0x8000 && field_802ECD88 == 0) {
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
    if (hit == 0x8000 && field_802ECD88 == 0) {
        RESUME_WITH_TARGET(enemy_select_band);
    }
}
