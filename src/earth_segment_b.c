#include "action_calls.h"
#include "triples.h"
#include "restart.h"
extern int func_80015FD8(int limit);
extern void pickup_action(void);
extern void func_80057980(void);

void earth_init_particle_velocity(ParticleNode *out, ParticleEmitter *spec)
{
    out->velocity[0] = func_80015FD8((int) spec->limits[0]);
    out->velocity[1] = func_80015FD8((int) spec->limits[1]);
    out->velocity[2] = func_80015FD8((int) spec->limits[2]);
    particle_set_acceleration(out, spec);
}

void earth_rope_hit_reaction(void)
{
    Actor *companion;

    func_80057980();
    /* The rope must already have its companion. Stock code performs an
     * unconditional write through this pointer after the hit reaction. */
    companion = g_current_controller->companion;
    companion->flags |= 0x20;
    animation_select_stream(0U, 0x30);
    animation_advance((byte *) player_actor);
    controller_wait(4);
    animation_advance((byte *) player_actor);
    controller_wait(4);
    animation_advance((byte *) player_actor);
    controller_wait(4);
    animation_select_stream(0U, 0x28);
    g_current_controller->stream += 0x10;
    animation_rate_init(2U);
    g_current_controller->request = 1;
    RESUME_WITH_TARGET(pickup_action);
}
