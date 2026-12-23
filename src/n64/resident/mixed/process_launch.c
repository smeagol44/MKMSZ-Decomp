#include "action_calls.h"
#include "restart.h"

extern void enemy_start_kind_cameras(void), pickup_action(void), fire_god_random_effect(void);
extern void wess_stop_tag(int), wess_play_tagged_event_with_params(int, int, int), camera_shake_process(int);
extern void hit_blood_process(void), texture_release(int), palette_release(short);
extern void actor_flip_facing(byte *), actor_apply_local_displacement(byte *, int, int);
extern Actor *actor_alloc(void);
extern byte music_track_params[], *field_801AF418;
extern int field_800A1610;

void fighter_start_dispatch(void)
{
    enemy_start_kind_cameras();
    g_current_controller->request = 0;
    RESUME(pickup_action);
}

void sfx_restart_after_delay(void)
{
    controller_wait((u16)g_current_controller->arg0);
    wess_stop_tag(1);
    wess_play_tagged_event_with_params((int)g_current_controller->arg1, 1, (int)music_track_params);
    controller_exit_current();
}

void camera_shake_unit_amplitude(void)
{
    camera_shake_process(1);
}

void camera_shake_single_tick(void)
{
    /* This process uses the actor word as a sentinel. */
    Controller *c = g_current_controller;
    c->actor = (Actor *)1;
    camera_shake_process(c->args[7]);
}

void fire_god_launch_six_effects(void)
{
    int i;
    for (i = 0; i < 6; i++) {
        controller_clone_alloc(0x28, fire_god_random_effect);
        controller_wait(4);
    }
    controller_exit_current();
}

void actor_flip_and_offset(byte *actor, short x, short y)
{
    actor_flip_facing(actor);
    actor_apply_local_displacement(actor, x, y);
}

void hit_blood_start(void)
{
    Controller *c;
    if (field_800A1610 >= 5) controller_exit_current();
    c = g_current_controller;
    c->arg1 = (struct Pickup *)0x50000;
    c->args[0] = -0x1000;
    hit_blood_process();
}

void effect_blood_unlimited(void)
{
    hit_blood_process();
}

/* 8005EF5C sets +708 before scheduling. The duplicate children read this
 * latch and borrow both handles. Leave six ticks after dropping the latch. */
void effect_run_owner(void)
{
    g_current_controller->args[3] = 1;
    animation_play_phase(4);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release((short)g_current_controller->actor->texture_copy);
    palette_release(g_current_controller->actor->palette + 0x80);
    g_current_controller->args[3] = 0;
    controller_wait(6);
    controller_exit_current();
}

void stage_insert_render_200_actor(void)
{
    Actor *actor = actor_alloc();
    actor->render = 0x200;
    actor->base = field_801AF418;
    actor_list_insert(actor, &active_actors);
    controller_exit_current();
}
