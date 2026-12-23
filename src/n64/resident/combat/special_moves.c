/* Conditions and entries shared by the special moves. */
#include "action_calls.h"
#include "triples.h"
#include "scene_trigger.h"
#include "animation_frames.h"
#include "actors.h"
#include "restart.h"

extern void input_install_owner_action(int, int);
extern int player_experience;
extern u32 game_clock;
extern int stage_id;
extern int texture_acquire(short width, short height);
extern void texture_release(int id);
extern int evaluate_power_tier(int);
extern int field_80111FD4;
extern void action_exit(Actor *);
extern Process field_800A14E0[];
extern Process field_800A1050[];
extern Controller *controller_find_masked(u16 type, u16 mask);
extern int special_any_opponent_frozen(void);
extern short floor_ice_active;

void controller_transfer_to_tagged(int arg0)
{
    Controller *controller;

    controller = controller_find_masked((-(g_current_controller->actor->tag == 2) & 0x205) | 0x204, 0xFFFFU);
    if (controller == 0) {
        input_install_owner_action(0, arg0);
    }
    if (controller->field680 == g_current_controller->actor->tag) {
        controller_exit_current();
        return;
    }
    input_install_owner_action(0, arg0);
}

int special_can_ice_clone(void)
{
    int temp_v0;

    if ((int) player_actor->velocity_y <= 0xB4782) {
        if (stage_id != 1) {
            temp_v0 = texture_acquire(0x80, 0x80);
            if (temp_v0 >= 0) {
                texture_release(temp_v0);
                if (((u16) g_player_controller->mana >= 0x60U) && (evaluate_power_tier(player_experience) >= 5) && ((int) (game_clock - field_80111FD4) >= 0x140)) {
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

int special_can_ice_up(void)
{
    if (g_current_controller->action == 0x1A || controller_find_masked(0x700, 0xFFFF)
        || floor_ice_active || evaluate_power_tier(player_experience) < 3)
        return 0x4000;
    return 0x8000;
}

int special_can_ice_down(void) {
    if ((special_any_opponent_frozen() & 0xFFFF) == 0x8000) return 0x4000;
    if (controller_find_masked(0x700, 0xFFFF) || floor_ice_active || evaluate_power_tier(player_experience) < 3) return 0x4000;
    return 0x8000;
}

int special_can_spend_full_mana(void) {
    if (g_player_controller->mana < 0xA6) return 0x4000;
    if (evaluate_power_tier(player_experience) < 9) return 0x4000;
    g_player_controller->mana -= 0xA6;
    return 0x8000;
}

int special_any_opponent_frozen(void)
{
    int i;
    Controller *c;
    for (i = 0; i < 4; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c && c->action == 0x610)
            return 0x8000;
    }
    return 0x4000;
}

void special_empty_entry(void) {}

void special_transfer(u16 idx)
{
    if (idx >= 3) {
        action_exit(g_current_controller->actor);
        return;
    }
    RESUME(field_800A1050[idx]);
}

void special_restart_by_index(u16 idx)
{
    if (idx > 21) {
        action_exit(g_current_controller->actor);
    } else {
        RESUME(field_800A14E0[idx]);
    }
}
