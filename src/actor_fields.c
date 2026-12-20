#include "animation_frames.h"

void func_800289E0(void) { g_current_controller->actor->flags |= 0x100; }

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

int func_8004DB3C(void)
{
    Controller *c = g_current_controller;
    if (c->field640->field6CC >= 3) c->field63C->flags |= 0x800;
    return 0x8000;
}

int func_8004DB70(void)
{
    g_current_controller->field63C->flags |= 0x800;
    return 0x8000;
}

void actor_advance_vertical_phase(void)
{
    Actor *actor = g_current_controller->actor;
    actor->phase += actor->step;
}

void actor_scale_vertex_rgb(Actor *actor)
{
#define SCALE_ROW(row, factor)                                             \
    actor->channels[row][0] = actor->channels[row][0] * actor->factor / 128; \
    actor->channels[row][1] = actor->channels[row][1] * actor->factor / 128; \
    actor->channels[row][2] = actor->channels[row][2] * actor->factor / 128; \
    actor->channels[row][3] = actor->channels[row][3] * actor->factor / 128
    SCALE_ROW(0, fieldFC);
    SCALE_ROW(1, fieldFE);
    SCALE_ROW(2, field100);
#undef SCALE_ROW
}
