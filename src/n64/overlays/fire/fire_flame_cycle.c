#include "action_calls.h"
#include "trigger_switch.h"
#include "fire.h"

extern byte field_800B12A0[];
extern Trigger *scene_trigger;
extern int random_uniform(unsigned int);
extern void effect_create_actor(int, byte *, int, int, int, int);
extern void sfx_play_panned(int, int, int), sfx_stop_descriptor(int);
extern signed char sfx_pan_at_world_x(int);

#define ENABLED (fire_flame_cycle_enabled)
#define TRIGGER(i) scene_trigger[fire_flame_rows[fire_flame_row][i]]
#define START(p, i) \
    (p).attempts = 5; \
    (p).x = TRIGGER(i).x; \
    (p).y = TRIGGER(i).y; \
    (p).z = TRIGGER(i).z; \
    (p).limits[1] = -50; \
    (p).limits[2] = -500; \
    (p).extent[1] = 64; \
    (p).lifetime = 8
#define EFFECT(p) \
    g_current_controller->actor = 0; \
    effect_create_actor(3, field_800B12A0, (p).x * 256, (p).y * 256, 15, 0)
#define MOVE(p, i) \
    (p).x = TRIGGER(i).x; \
    (p).y = TRIGGER(i).y
#define STOP(p) \
    (p).attempts = 0; \
    (p).limits[1] = -120; \
    (p).limits[2] = 0; \
    (p).extent[1] = 40; \
    (p).lifetime = 12

void fire_cycle_trigger_effects(void)
{
    StageSound sound;
    int active = 0;
    int ticks = 0;
    /* The first enabled pass sets skip and sound before the active path. */
    int skip;

    fire_flame_row = 0;
    for (;;) {
        if ((ENABLED != 0) & (active == 0)) {
            skip = (u32)random_uniform(32) < 17;
            START(fire_emitter_first, 0);
            START(fire_emitter_second, 1);
            sfx_play_panned(0x142, 0, sfx_pan_at_world_x(fire_emitter_second.x));
            sfx_play_tagged(0x144, 10, 0, &sound.trigger);
            active = 1;
            sound.trigger.pan = sfx_pan_at_world_x(fire_emitter_second.x);
            wess_queue_tag_update(10, &sound);
            START(fire_emitter_third, 2);
        } else if (ENABLED) {
            if (++ticks >= 9) {
                EFFECT(fire_emitter_first);
                EFFECT(fire_emitter_second);
                EFFECT(fire_emitter_third);
                ticks = 0;
                if (skip) {
                    fire_flame_row += 2;
                    if (fire_flame_row >= 4) {
                        if (fire_flame_row & 1) {
                            skip = 0;
                            fire_flame_row = 0;
                        } else {
                            fire_flame_row = 1;
                        }
                    }
                } else {
                    if (++fire_flame_row >= 4) {
                        skip = 1;
                        fire_flame_row = 0;
                    }
                }
                MOVE(fire_emitter_first, 0);
                MOVE(fire_emitter_second, 1);
                MOVE(fire_emitter_third, 2);
                sfx_play_panned(0x142, 0, sfx_pan_at_world_x(fire_emitter_second.x));
                sound.trigger.pan = sfx_pan_at_world_x(fire_emitter_second.x);
                wess_queue_tag_update(10, &sound);
            }
        }
        if ((ENABLED == 0) & (active != 0)) {
            sfx_stop_descriptor(0x144);
            active = 0;
            ticks = 0;
            fire_flame_row = 0;
            STOP(fire_emitter_first);
            STOP(fire_emitter_second);
            STOP(fire_emitter_third);
        }
        controller_wait(4);
    }
}
