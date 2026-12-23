#include "action_calls.h"
extern int palette_acquire(byte *, short, short);
extern void wess_stop_tag(int), wess_play_tagged_event_with_params(int, int, int);
extern int field_800B1538[];
extern byte music_track_params[];
typedef struct {
    u16 count;
    byte pad2[6];
} CounterView;
extern CounterView field_801AE724[];
void fighter_dissolve_by_kind(void)
{
    Actor *a = g_current_controller->actor;
    u16 t = a->kind;
    if (t == 9 || t == 10 || (t == 20 || t == 13) || (t == 19 || t == 17) || t == 14) {
        controller_wait(60);
        a->palette = palette_acquire(a->base + field_800B1538[a->kind] + 4, 256, 0) - 128;
        animation_select_stream(0, 50);
        if (a->kind == 17) {
            wess_stop_tag(1);
            wess_play_tagged_event_with_params(0x235, 1, (int)music_track_params);
        }
        gameplay_sfx_wrapper(71, 0, sfx_pan_from_view());
        animation_play_phase(6);
        field_801AE724[a->spawn_slot].count--;
        actor_list_remove(a, &active_actors);
        controller_exit_current();
    }
    gameplay_sfx_wrapper(71, 0, sfx_pan_from_view());
    field_801AE724[a->spawn_slot].count--;
    actor_list_remove(a, &active_actors);
    controller_exit_current();
}
