#include "animation_frames.h"

extern int animation_advance(byte *);

void player_set_horizontal_velocity(byte *data, u32 velocity)
{
    Actor *actor = (Actor *)data;
    actor->saved_velocity_x = velocity;
    actor->velocity_x = velocity;
}

/* Most periods advance on the first tick. The long period waits in full. */
void animation_rate_init(u16 period)
{
    Controller *controller = g_current_controller;
    ANIMATION_PERIOD(controller) = period;
    controller->timer = period == ANIMATION_LONG_PERIOD ? ANIMATION_LONG_PERIOD : 1;
}

/* Keep the predecrement and unsigned halfword wrap. A zero stream word
 * suppresses both interpreters, but only after the timer has reloaded. */
void animation_rate_advance(void)
{
    Controller *controller = g_current_controller;
    Actor *actor = controller->actor;
    if (--controller->timer == 0) {
        controller->timer = ANIMATION_PERIOD(controller);
        if (*(u32 *)controller->stream) {
            if (actor->flags & ACTOR_SCRIPTED_ANIMATION)
                animation_advance((byte *)actor);
            else
                animation_step_bounds_stream(actor);
        }
    }
}

void actor_flip_facing(byte *data)
{
    Actor *actor = (Actor *)data;
    actor->render ^= ACTOR_FLIP_X;
    actor_render_descriptor_bind(actor, actor->descriptor);
}

void actor_flip_vertical(byte *data)
{
    Actor *actor = (Actor *)data;
    actor->render ^= ACTOR_FLIP_Y;
    actor_render_descriptor_bind(actor, actor->descriptor);
}

/* Only the live horizontal velocity changes. The saved copy is untouched. */
void projectile_velocity_rate_setup(byte *data, u32 velocity, u16 period)
{
    Actor *actor = (Actor *)data;
    if (actor->render & ACTOR_FLIP_X)
        actor->velocity_x = -velocity;
    else
        actor->velocity_x = velocity;
    animation_rate_init(period);
}
