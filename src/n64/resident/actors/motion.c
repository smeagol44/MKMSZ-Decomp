#include "actors.h"

extern int field_802E7DFC, field_80291C08;
extern void player_set_horizontal_velocity(Actor *, u32);
extern void animation_select_second_phase(int), animation_play_phase(u16);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_kind_sound(int, int, signed char, u16);
extern void gameplay_sfx_wrapper(int, int, int);
extern void actor_render_descriptor_bind(Actor *, u32 *);
extern void controller_wait(int);

void actor_set_input_map(Actor *a, int input_map)
{
    if (a == player_actor) field_802E7DFC = input_map;
    else field_80291C08 = input_map;
}

void actor_clear_motion(Actor *a)
{
    a->velocity_y = 0;
    a->velocity_x = 0;
    a->acceleration_y = 0;
    player_set_horizontal_velocity(a, 0);
}

/* Walk a nonempty zero-terminated phase backwards. The first yield is
 * for its last descriptor, the last yield is for the saved start. */
void animation_play_phase_reverse(Actor *a, u16 delay)
{
    Controller *c;
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    while (*(u32 *)g_current_controller->stream) g_current_controller->stream += 4;
    do {
        c = g_current_controller;
        c->stream -= 4;
        actor_render_descriptor_bind(a, (u32 *)(c->actor->base + *(u32 *)c->stream));
        controller_wait(delay);
    } while ((u32)g_current_controller->stream != g_current_controller->args[6]);
}

void fighter_play_landing_sound(void)
{
    u16 id = g_current_controller->actor->kind;
    if ((id != 11) & (id != 29)) {
        gameplay_sfx_wrapper(16, 0, sfx_pan_from_view());
        sfx_play_kind_sound(10, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    }
}

void animation_repeat_get_up_phase(u16 delay, u16 repeats)
{
    animation_select_second_phase(30);
    g_current_controller->args[7] = (u32)g_current_controller->stream;
    do {
        g_current_controller->stream = (byte *)g_current_controller->args[7];
        animation_play_phase(delay);
    } while (--repeats);
}

#include "triples.h"

/* The indirect step and both bounce wrappers pass the emitter in a1. */
void motion_step_three_components(ParticleNode *v, ParticleEmitter *unused)
{
    v->velocity[0] += v->acceleration[0];
    v->velocity[1] += v->acceleration[1];
    v->velocity[2] += v->acceleration[2];
    v->ticks++;
    v->position[0] += v->velocity[0];
    v->position[1] += v->velocity[1];
    v->position[2] += v->velocity[2];
}
