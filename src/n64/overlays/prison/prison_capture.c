#include "action_calls.h"
#include "target_access.h"

extern void wess_stop_tag(int), wess_play_tagged_event_with_params(int, int, int);
extern byte input_map_empty[], music_track_params[], *player_package;
extern int trigger_window_fade_step;
extern void prison_player_hold_capture(void), prison_show_capturing_boss(void), prison_run_capture_attackers(void);
extern void player_set_horizontal_velocity(byte *, u32);
extern void hit_blood_start(void), sfx_play_random_kind_sound(int, unsigned, int, int, int);
extern signed char sfx_pan_at_fixed_x(int);

/* Stock reloads the action between the two pairs of tests. */
static __inline__ int waiting_for_action(Controller *player)
{
    __asm__ __volatile__("" ::: "memory");
    return player->action != 0x307 && player->action != 0x30E;
}

void prison_stage_capture(void)
{
    Controller *child, *player, *self;
    byte *base;
    register u32 index __asm__("$7");
    Actor *hero;

    while (player_actor->x <= 0x3A42FF ||
           (player = g_player_controller)->airborne_ticks ||
           (player->action != 0x303 && player->action != 0x305 &&
            waiting_for_action(player))) {
        if (player_actor->x > 0x3A42FF)
            special_lock = 1;
        controller_wait(2);
    }
    wess_stop_tag(1);
    wess_play_tagged_event_with_params(0x234, 1, (int)music_track_params);
    actor_set_input_map(player_actor, (int)input_map_empty);
    special_lock = 1;
    install_action(g_player_controller, prison_player_hold_capture);
    g_current_controller->arg0 = (int)g_current_controller;
    controller_clone_alloc(0x15, prison_show_capturing_boss);
    controller_clone_alloc(0x15, prison_run_capture_attackers);
    if (player_actor->render & 0x10) {
        index = ((u32 *)player_package)[3];
        g_player_controller->stream = player_package + index;
        g_player_controller->animation_period = 1;
        g_player_controller->timer = 1;
        controller_wait(8);
    }
    g_player_controller->action = 0x30E;
    g_player_controller->stream = player_package + ((u32 *)player_package)[43];
    g_player_controller->animation_period = 2;
    g_player_controller->timer = 1;
    player_set_horizontal_velocity((byte *)player_actor, 0x90000);
    self = g_current_controller;
    trigger_window_fade_step = 0x40;
    __asm__ __volatile__("" ::: "memory");
    if (self->arg0)
        do {
            controller_wait(2);
        } while (g_current_controller->arg0);
    player_set_horizontal_velocity((byte *)player_actor, 0);
    g_current_controller->stream = (byte *)0x8000;
    g_current_controller->args[6] = player_actor->x;
    g_current_controller->args[7] = player_actor->y;
    g_current_controller->arg0 = player_actor->z;
    sfx_play_kind_sound(0x10, 0, sfx_pan_at_fixed_x(player_actor->x), g_player_controller->actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_at_fixed_x(player_actor->x), g_player_controller->actor->kind);
    child = controller_clone_alloc(0x15, hit_blood_start);
    hero = player_actor;
    base = player_package;
    TARGET_AT(Actor *, child, 0x6E0) = hero;
    index = ((u32 *)base)[30];
    g_player_controller->stream = base + index;
    g_player_controller->animation_period = 2;
    g_player_controller->timer = 1;
    while (*(u32 *)g_player_controller->stream)
        controller_wait(2);
    gameplay_sfx_wrapper(0x122, 0, 0x40);
    g_player_controller->stream += 4;
    g_player_controller->animation_period = 1;
    g_player_controller->timer = 1;
    __asm__ __volatile__("" ::: "memory");
    trigger_window_fade_step = 0x40;
    for (;;)
        controller_wait(2);
}
