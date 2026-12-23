#include "action_calls.h"
extern short field_8009A8A0;
extern short undead_scorpion_flag;
extern Controller *field_802909E0;
extern byte music_track_params[];
extern Actor *uppercut_prop_actor;
extern u16 strike_was_blocked;
extern void sfx_play_player_1b_or_1c(void);
extern int action_run_strike_window(u16 mode, u16 ticks, u16 action, short index, u16 count, u16 sel);
extern void animation_start_primary(short index);
extern void combo_finish(void);
extern void sfx_restart_after_delay(void);
extern void player_scripted_uppercut_effects(void);
extern void sfx_play_random_kind_sound(int base, unsigned int n, int b, int c, int d);
extern void sfx_play_panned(int slot, int arg, int value);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern void wess_stop_tag(int);
extern int stage_id;
extern void boss_scripted_uppercut_defeat(void);

void player_uppercut(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *controller;
    u16 result;

    action_begin(actor);
    sfx_play_player_1b_or_1c();
    sfx_play_random_kind_sound(0, 2U, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_start_primary(0xB);
    controller_wait(1);
    animation_advance((byte *)actor);
    controller_wait(1);
    if (field_802909E0 != 0) {
        controller = field_802909E0;
        field_802909E0 = 0;
        special_lock = 1;
        g_current_controller->action = 0x10E;
        if (stage_id == 0) {
            undead_scorpion_flag = 1;
        } else {
            field_8009A8A0 = 0;
        }
        controller_clone_alloc(0x15, player_scripted_uppercut_effects);
        animation_advance((byte *)actor);
        controller_wait(1);
        controller->saved_entry = boss_scripted_uppercut_defeat;
        install_action(controller, boss_scripted_uppercut_defeat);
        controller_wait(1);
        animation_advance((byte *)actor);
        if (uppercut_prop_actor != 0) {
            uppercut_prop_actor->flags &= ~0x20;
            uppercut_prop_actor->x = player_actor->x + (player_actor->render & 0x10 ? -0x58F9u : 0x58F9u);
            uppercut_prop_actor->y = player_actor->y + 0x1DBCu;
        }
        sfx_play_panned(0x1A, 0, sfx_pan_from_view());
        controller_wait(2);
        controller_wait(0xB4);
        g_current_controller->stream += 8;
        if (uppercut_prop_actor != 0) {
            uppercut_prop_actor->acceleration_y = 0x7851;
        }
        wess_stop_tag(1);
        if (stage_id == 0) {
            wess_play_tagged_event_with_params(0x212, 1, (int)music_track_params);
            g_current_controller->arg0 = 0xB4;
            g_current_controller->arg1 = (struct Pickup *)0x210;
        } else {
            wess_play_tagged_event_with_params(0x242, 1, (int)music_track_params);
            g_current_controller->arg0 = 0xB4;
            g_current_controller->arg1 = (struct Pickup *)0x23E;
        }
        controller_clone_alloc(0x15, sfx_restart_after_delay);
        special_lock = 0;
    }
    g_current_controller->strike_index = 8;
    result = action_run_strike_window(0U, 2U, 0x10EU, 0xB, 1U, 8U) & 0xFFFF;
    g_current_controller->action = 0x603;
    if (result == 0x4000) {
        controller_wait(10);
    } else if (strike_was_blocked == 1) {
        controller_wait(18);
    } else {
        if (g_current_controller->opponent->trait_flags & 0x200) {
            special_lock = 1;
            controller_wait(0x38);
            special_lock = 0;
        }
        controller_wait(32);
    }
    g_current_controller->action = 0x603;
    animation_play_phase(4U);
    combo_finish();
}
