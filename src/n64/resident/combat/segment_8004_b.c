#include "action_calls.h"
extern int field_8011200C;
extern u32 field_802C0CE8;
extern int stage_id;
extern int texture_acquire(short width, short height);
extern void texture_release(int id);
extern int evaluate_power_tier(int);
extern int field_80111FD4;
extern void projectile_velocity_rate_setup(byte *actor, u32 velocity, u16 period);
extern void actor_flip_and_offset(byte *actor, short x, short y);
extern int controller_test_input(Controller *, int);

int special_can_ice_clone(void)
{
    int temp_v0;

    if ((int) player_actor->velocity_y <= 0xB4782) {
        if (stage_id != 1) {
            temp_v0 = texture_acquire(0x80, 0x80);
            if (temp_v0 >= 0) {
                texture_release(temp_v0);
                if (((u16) g_player_controller->mana >= 0x60U) && (evaluate_power_tier(field_8011200C) >= 5) && ((int) (field_802C0CE8 - field_80111FD4) >= 0x140)) {
                    g_player_controller->mana -= 0x60;
                    return 0x8000;
                }

                return 0x4000;
            }
        }

        return 0x4000;
    }
    return 0x4000;
}

void special_empty_entry(void) {}

void projectile_setup_rate_from_velocity(byte *arg0)
{
    int var_a1;

    var_a1 = (*(int *)((byte *)arg0 + 0x14));
    if (var_a1 < 0) {
        var_a1 = -var_a1;
    }
    projectile_velocity_rate_setup(arg0, (u32) var_a1, g_current_controller->animation_period);
}

void player_begin_projectile_recovery(void)
{
    g_current_controller->action = 0x604;
}

void actor_flip_and_shift_x(byte *arg0, short arg1)
{
    u16 temp_s1;

    temp_s1 = (*(u16 *)((byte *)arg0 + 0x30));
    actor_flip_and_offset(arg0, arg1, 0);
    (*(u16 *)((byte *)arg0 + 0x30)) = temp_s1;
}

void combo_test_store_controller(void)
{
    g_current_controller->field68C = g_current_controller;
}

int combo_test_never(void)
{
    return 0x4000;
}

int combo_test_up(void)
{
    return controller_test_input(g_current_controller, 0x1000) & 0xFFFF;
}

int combo_test_down(void)
{
    return controller_test_input(g_current_controller, 0x4000) & 0xFFFF;
}
