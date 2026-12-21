#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"
#include "fire_particle.h"

extern short field_802F16E4[][3], field_802F18CE;
extern byte field_802F18C0[], field_800B12A0[];
extern Trigger *scene_trigger;
extern int random_uniform(unsigned int);
extern void func_8005EF5C(int, byte *, int, int, int, int);
extern void func_80064C18(int, int, int), sfx_stop_descriptor(int);
extern signed char func_800650EC(int);

#define ENABLED (*(short *)field_802F18C0)
#define TRIGGER(i) scene_trigger[field_802F16E4[field_802F18CE][i]]
#define START(p, i) \
    (p).field3C = 5; \
    (p).x = TRIGGER(i).x; \
    (p).y = TRIGGER(i).y; \
    (p).z = TRIGGER(i).z; \
    (p).field1A = -50; \
    (p).field1C = -500; \
    (p).field6C = 64; \
    (p).field34 = 8
#define EFFECT(p) \
    g_current_controller->actor = 0; \
    func_8005EF5C(3, field_800B12A0, (p).x * 256, (p).y * 256, 15, 0)
#define MOVE(p, i) \
    (p).x = TRIGGER(i).x; \
    (p).y = TRIGGER(i).y
#define STOP(p) \
    (p).field3C = 0; \
    (p).field1A = -120; \
    (p).field1C = 0; \
    (p).field6C = 40; \
    (p).field34 = 12

void fire_cycle_trigger_effects(void)
{
    StageSound sound;
    int active = 0;
    int ticks = 0;
    /* The first enabled pass sets skip and sound before the active path. */
    int skip;

    field_802F18CE = 0;
    for (;;) {
        if ((ENABLED != 0) & (active == 0)) {
            skip = (u32)random_uniform(32) < 17;
            START(field_802F1148, 0);
            START(field_802F11C8, 1);
            func_80064C18(0x142, 0, func_800650EC(field_802F11C8.x));
            sfx_play_tagged(0x144, 10, 0, &sound.trigger);
            active = 1;
            sound.trigger.pan = func_800650EC(field_802F11C8.x);
            wess_queue_tag_update(10, &sound);
            START(field_802F1248, 2);
        } else if (ENABLED) {
            if (++ticks >= 9) {
                EFFECT(field_802F1148);
                EFFECT(field_802F11C8);
                EFFECT(field_802F1248);
                ticks = 0;
                if (skip) {
                    field_802F18CE += 2;
                    if (field_802F18CE >= 4) {
                        if (field_802F18CE & 1) {
                            skip = 0;
                            field_802F18CE = 0;
                        } else {
                            field_802F18CE = 1;
                        }
                    }
                } else {
                    if (++field_802F18CE >= 4) {
                        skip = 1;
                        field_802F18CE = 0;
                    }
                }
                MOVE(field_802F1148, 0);
                MOVE(field_802F11C8, 1);
                MOVE(field_802F1248, 2);
                func_80064C18(0x142, 0, func_800650EC(field_802F11C8.x));
                sound.trigger.pan = func_800650EC(field_802F11C8.x);
                wess_queue_tag_update(10, &sound);
            }
        }
        if ((ENABLED == 0) & (active != 0)) {
            sfx_stop_descriptor(0x144);
            active = 0;
            ticks = 0;
            field_802F18CE = 0;
            STOP(field_802F1148);
            STOP(field_802F11C8);
            STOP(field_802F1248);
        }
        controller_wait(4);
    }
}
