#include "animation_frames.h"

void actor_disable_separation(void) { g_current_controller->actor->flags |= 0x100; }

void animation_load_period(void)
{
    Controller *c = g_current_controller;
    byte *stream = c->stream;
    c->stream += 4;
    c->timer = ((u16 *)stream)[1];
    ANIMATION_PERIOD(c) = c->timer;
}

void actor_set_vertex_rgb(Actor *actor, signed char red, signed char green, signed char blue)
{
    int i;
    for (i = 0; i < 4; i++) {
        actor->channels[0][i] = red;
        actor->channels[1][i] = green;
        actor->channels[2][i] = blue;
    }
}

int combat_halve_damage_after_three_hits(void)
{
    Controller *c = g_current_controller;
    if (c->opponent->combo_hits >= 3) c->opponent_actor->flags |= 0x800;
    return 0x8000;
}

int combat_halve_damage(void)
{
    g_current_controller->opponent_actor->flags |= 0x800;
    return 0x8000;
}

void actor_advance_vertical_phase(void)
{
    Actor *actor = g_current_controller->actor;
    actor->velocity_y += actor->acceleration_y;
}

void actor_scale_vertex_rgb(Actor *actor)
{
#define SCALE_ROW(row, factor)                                             \
    actor->channels[row][0] = actor->channels[row][0] * actor->factor / 128; \
    actor->channels[row][1] = actor->channels[row][1] * actor->factor / 128; \
    actor->channels[row][2] = actor->channels[row][2] * actor->factor / 128; \
    actor->channels[row][3] = actor->channels[row][3] * actor->factor / 128
    SCALE_ROW(0, red_scale);
    SCALE_ROW(1, green_scale);
    SCALE_ROW(2, blue_scale);
#undef SCALE_ROW
}
