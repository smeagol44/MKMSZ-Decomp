/* Prison: visual effects and particles. */
#include "action_calls.h"

extern byte *pickup_resources;
extern byte *prison_intro_file;
extern void effect_create_actor(int, byte *, int, int, int, int);
extern void wess_stop_tag(int);
extern void texture_release(int id);
extern void palette_release(short id);
extern void controller_remove(Controller *target);
extern void controller_exit_current(void);
extern void animation_rate_init(u16 period);
extern void animation_rate_advance(void);
#define STREAM_INT (*(int *)&g_current_controller->stream)
typedef struct { int w[16]; } Block40;

void prison_run_opening_effect(void)
{
    byte *saved = pickup_resources;
    short i;
    int limit;
    Actor *a;
    int unused[6];

    pickup_resources = prison_intro_file;
    g_current_controller->actor = 0;
    effect_create_actor(1, prison_intro_file + 0x1CD38, -0x28D00, -0x3358, 0, 0);
    pickup_resources = saved;
    controller_remove(g_current_controller->actor->owner);
    i = 0;
    limit = STREAM_INT;
    animation_rate_init(1);
    a = g_current_controller->actor;
    ((short *)&a->scale)[1] = 0x1C0;
    ((short *)&a->scale)[0] = 0x1C0;
    gameplay_sfx_wrapper(0x1EA, 0x12, 0);
    do {
        animation_rate_advance();
        controller_wait(2);
    } while (++i < 60);
    wess_stop_tag(0x12);
    gameplay_sfx_wrapper(0x22F, 0, 0);
    STREAM_INT -= 8;
    while (limit < STREAM_INT) {
        animation_advance((byte *)g_current_controller->actor);
        STREAM_INT -= 8;
        controller_wait(2);
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release((short)g_current_controller->actor->texture_copy);
    palette_release(g_current_controller->actor->palette + 0x80);
    controller_exit_current();
}

void prison_loop_actor_animation(void)
{
    for (;;) {
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(((u16 *)&g_current_controller->arg0)[1]);
    }
}

void prison_copy_actor_block(void)
{
    for (;;) {
        *(Block40 *)((byte *)g_current_controller->actor + 0x60) = *(Block40 *)((byte *)g_current_controller->arg1 + 0x60);
        controller_wait(((u16 *)&g_current_controller->arg0)[1]);
    }
}
