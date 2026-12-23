#include "action_calls.h"
extern int fire_god_voice_is_playing(void);
extern int strike_query(int, int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void actor_step_with_partner(int, int);
extern void actor_remove_attachments(void), animation_skip_phase(void);
extern void fire_god_advance_effect(void);
extern byte *strike_lists_by_kind[];
void fire_god_advance(void)
{
    int result = 0x4000;
    int i, j;
    Controller *saved;
    action_begin(g_current_controller->actor);
    if (!fire_god_voice_is_playing()) sfx_play_random_sound(0x164, 5, 0, sfx_pan_from_view());
    animation_select_stream(1, 2);
    animation_play_phase(5);
    controller_clone_alloc(0x800, fire_god_advance_effect)->field680 = (u32)g_current_controller;
    controller_wait(2);
    gameplay_sfx_wrapper(0x153, 0, sfx_pan_from_view());
    saved = g_current_controller;
    g_current_controller = saved->attachment->owner;
    animation_select_stream(1, 3);
    g_current_controller = saved;
    for (i = 0; i < 20; i++) {
        actor_step_with_partner(0x5C00, 0);
        for (j = 0; j < 2; j++) {
            if (result == 0x4000)
                result = (u16)strike_query(*(int *)(strike_lists_by_kind[g_current_controller->actor->kind] + 0x38), 0);
            if (result == 0x8000) break;
            controller_wait(1);
        }
        if (result == 0x8000) break;
    }
    if (result == 0x8000) {
        for (i = 0; i < 6; i++) {
            actor_step_with_partner(0x5C00, 0);
            controller_wait(4);
        }
    }
    actor_remove_attachments();
    animation_select_second_phase(0x43);
    animation_skip_phase();
    animation_play_phase(5);
}
