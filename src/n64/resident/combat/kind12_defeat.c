#include "action_calls.h"
#include "stage_sound.h"
#include "target_access.h"
extern void controller_remove_masked(u16, u16);
extern void emit_particles_at_snapshot(void);
extern byte music_track_params[];
extern signed char field_802C187B;
extern void track_actor_x_window(void);
extern void fire_god_emit_fragments(void);
extern void wait_for_pickup_handoff(void);
extern void fire_god_run_defeat_effect(void);
extern void camera_shake_one_tick(void);
extern void sfx_play_random_kind_sound(int base, unsigned int n, int b, int c, int d);
extern void sfx_play_panned(int slot, int arg, int value);
extern void sfx_play_random_sound(int base, unsigned int n, int arg, int value);
extern void wess_play_tagged_event_with_params(int id, int tag, int paramsAddress);
extern void wess_stop_tag(int tag);

void fire_god_run_defeat(void)
{
    Actor *actor;
    Controller *owner;
    register Controller *emitter __asm__("$4");
    int repeats;
    int pulses;

    actor = g_current_controller->actor;
    controller_clone_alloc(0x15, wait_for_pickup_handoff);
    controller_remove_masked(0x51U, 0xFFFFU);

    /* The second child keeps a slot address across waits.
     * It can still read this actor after removal. See omega13-ice.md. */
    g_current_controller->arg0 = 1000;
    g_current_controller->args[0] = 0xFFFE0000;
    g_current_controller->arg1 = (struct Pickup *)actor;
    g_current_controller->args[1] = 0x20000;
    controller_clone_alloc(0x15, track_actor_x_window);

    wess_stop_tag(1);
    *(int *)music_track_params = 0x100;
    field_802C187B = 1;
    wess_play_tagged_event_with_params(0x22F, 1, (int)music_track_params);
    action_begin(actor);
    sfx_play_random_sound(0x14B, 2U, 0, sfx_pan_from_view());
    animation_select_stream(0U, 0x21);
    animation_play_phase(2U);
    sfx_play_panned(0x144, 0, sfx_pan_from_view());
    repeats = 0;
    do {
        animation_select_stream(1U, 4);
        animation_play_phase(4U);
        sfx_play_random_kind_sound(2, 4, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
        repeats += 1;
    } while (repeats < 4);
    sfx_play_panned(0x15E, 0, sfx_pan_from_view());
    sfx_play_kind_sound(12, 0, sfx_pan_from_view(), g_current_controller->actor->kind);

    /* The first two writes issue in the following waits. Never put a
     * guard around a failed clone. The guest still attempts the store. */
    pulses = 0;
    controller_wait(1);
    TARGET_DELAY_SLOT_AT(int, controller_clone_alloc(0x15, fire_god_run_defeat_effect), 0x680) = -0x5000;
    controller_wait(1);
    TARGET_DELAY_SLOT_AT(int, controller_clone_alloc(0x15, fire_god_run_defeat_effect), 0x680) = -0x2800;
    controller_wait(1);
    TARGET_AT(int, controller_clone_alloc(0x15, fire_god_run_defeat_effect), 0x680) = -0x7800;
    do {
        animation_select_stream(1U, 4);
        animation_play_phase(4U);
        pulses += 1;
    } while (pulses < 5);
    sfx_play_panned(0x16D, 0, sfx_pan_from_view());

    TARGET_DELAY_SLOT_AT(Actor *, controller_clone_alloc(0x15, fire_god_emit_fragments), 0x6E0) =
        g_current_controller->actor;

    /* The emitter takes its coordinates from this controller once.
     * Its particles separately inherit the actor for the facing bit. */
    emitter = controller_clone_alloc(0x28, emit_particles_at_snapshot);
    owner = g_current_controller;
    TARGET_AT(u32, emitter, 0x680) = 14;
    TARGET_AT(int, emitter, 0x688) = -0xA00;
    TARGET_DELAY_SLOT_AT(Controller *, emitter, 0x684) = owner;

    camera_shake_one_tick();
    animation_select_stream(1U, 5);
    animation_play_phase(10);
    camera_shake_one_tick();
    sfx_stop_descriptor(0x144);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
