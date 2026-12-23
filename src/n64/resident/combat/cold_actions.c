#include "action_calls.h"
#include "target_access.h"

extern void emit_particles_at_owner(void), camera_shake_one_tick(void), sfx_stop_descriptor(int);
extern void reaction_preamble(int, int, int, int);
extern void sfx_play_random_kind_sound(int, unsigned, int, int, int);
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);

void fire_launch_reaction(void)
{
    Controller *child, *owner;

    sfx_play_random_kind_sound(13, 3, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, 0, 1, 0);
    camera_shake_one_tick();

    /* This emitter resamples the owner for each particle. The parent
     * issues both stores even for an empty pool, +684 in a delay slot. */
    child = controller_clone_alloc(0x100, emit_particles_at_owner);
    owner = g_player_controller;
    TARGET_AT(u32, child, 0x680) = 7;
    TARGET_DELAY_SLOT_AT(Controller *, child, 0x684) = owner;

    gameplay_sfx_wrapper(0x143, 0, sfx_pan_from_view());
    if (g_current_controller == g_player_controller)
        pad_schedule_pulses(25, 60, 15, 3, 0, 6, 5, 6);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0x1CCCC, -0x10EB85, 0x7851, 5, 30);
    camera_shake_one_tick();
    sfx_stop_descriptor(0x143);
    fighter_land_hard();
}

extern int field_80111FD4;
extern volatile u32 field_802C0CE8;
extern byte field_8009F988[];
extern void fighter_show_in_front(void), special_ice_clone_process(void);
extern void player_set_horizontal_velocity(byte *, u32);

void player_ice_clone(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *child;
    register Actor *mover __asm__("$4");
    register int velocity __asm__("$5");

    actor_clear_motion(actor);
    actor->flags |= 4;
    fighter_show_in_front();
    g_current_controller->control_flags |= 0x10;
    actor_set_input_map(g_current_controller->actor, (int)field_8009F988);
    g_current_controller->action = 0x202;
    field_80111FD4 = field_802C0CE8;

    /* Forward both target links. The second store is in the stream
     * selector call delay slot, before the stream can advance. */
    child = controller_clone_alloc(0x204, special_ice_clone_process);
    TARGET_AT(Actor *, child, 0x63C) = g_current_controller->opponent_actor;
    TARGET_DELAY_SLOT_AT(Controller *, child, 0x640) = g_current_controller->opponent;

    animation_select_stream(0, 27);
    g_current_controller->stream += 4;
    if (g_current_controller->actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, 0x64CCC);
    else
        player_set_horizontal_velocity((byte *)actor, -0x64CCC);

    /* Keep the just-selected horizontal speed. GCC prepares these
     * arguments before reloading the controller for the callback clear. */
    mover = actor;
    velocity = 13;
    __asm__("" : : "r"(mover), "r"(velocity));
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(mover, velocity, -0x60000, 0x7851, 3, -1);
    g_current_controller->action = 0x304;
    actor_face_opponent(actor);
    animation_select_stream(0, 26);
    animation_advance((byte *)actor);
    controller_wait(3);
    action_exit(actor);
}
