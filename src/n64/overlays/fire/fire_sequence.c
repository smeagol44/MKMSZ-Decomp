#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"
#include "fire_particle.h"

extern byte field_802C1870[], field_802F18C0[];
extern signed char field_802C187B;
extern short fire_802F18C4, fire_802F18C6[4], field_802F18C2;
extern short field_802F17B0[], field_802F17C4[], field_802F17F8[];
extern Trigger *scene_trigger;
extern void func_800627B0(int, int, int, int, int);
extern void func_800649F8(void);
extern void func_80064C18(int, int, int), sfx_stop_descriptor(int);
extern signed char func_800650EC(int), func_80065200(int);
extern void wess_play_tagged_event_with_params(int, int, int);

#define FIRST field_802F1148
#define SECOND field_802F11C8
#define BURST(p) func_800627B0(((p).x - 16) * 256, ((p).x + 16) * 256, \
                               ((p).y - 32) * 256, (p).y * 256, 9)
#define START(p, i) \
    (p).x = scene_trigger[fire_802F18C6[i]].x; \
    (p).y = scene_trigger[fire_802F18C6[i]].y; \
    (p).z = scene_trigger[fire_802F18C6[i]].z; \
    (p).field3C = 6
#define UPDATE_SOUND() do { \
    short distance; \
    sound.trigger.pan = func_80065200(position); \
    distance = (position >> 8) - (player_actor->x >> 8) < 0 ? \
        (player_actor->x >> 8) - (position >> 8) : (position >> 8) - (player_actor->x >> 8); \
    distance = (short)distance >> 3; \
    if (distance > 127) distance = 127; \
    distance = 127 - distance; \
    sound.trigger.level = distance; \
    wess_queue_tag_update(9, &sound); \
} while (0)

void fire_run_paired_effect_sequence(void)
{
    StageSound sound;
    int position, count, x, ticks;
    short playing;
    short *sequence;
    /* Entry clears the selector before the first pass through the idle arm. */
    int more;

    field_802F18C2 = 0;
    fire_802F18C4 = 0;
    playing = 0;
    func_800649F8();
    *(int *)field_802C1870 = 0x100;
    field_802C187B = 1;
    wess_play_tagged_event_with_params(0x22D, 1, (int)field_802C1870);
    sequence = 0;
    for (;;) {
        if (!fire_802F18C4) {
            field_802F18C2 = 0;
            sequence = 0;
            more = 0;
            if (playing) {
                playing = 0;
                sfx_stop_descriptor(0x144);
            }
            if (!*(short *)field_802F18C0) {
                if (FIRST.field3C)
                    BURST(FIRST);
                FIRST.field3C = 0;
                if (SECOND.field3C)
                    BURST(SECOND);
                SECOND.field3C = 0;
            }
        } else {
            field_802F18C2 = 0;
            if (!more) {
                if (fire_802F18C4 == 1)
                    sequence = field_802F17B0;
                else if (fire_802F18C4 == 2)
                    sequence = field_802F17C4;
                else
                    sequence = field_802F17F8;
            }
            FIRST.field3C++;
            SECOND.field3C++;
            position = 0;
            count = 0;
            if (*sequence++) {
                START(FIRST, 0);
                controller_wait(10);
                func_80064C18(0x142, 0, func_800650EC(FIRST.x));
                position += FIRST.x;
                count++;
                field_802F18C2 |= 1;
            }
            if (*sequence++) {
                count++;
                if (!FIRST.field3C) {
                    START(FIRST, 1);
                    x = FIRST.x;
                    position += x;
                } else {
                    START(SECOND, 1);
                    x = SECOND.x;
                    position += x;
                }

                controller_wait(10);
                func_80064C18(0x142, 0, func_800650EC(x));
                field_802F18C2 |= 2;
            }
            if (*sequence++) {
                START(SECOND, 2);
                controller_wait(10);
                func_80064C18(0x142, 0, func_800650EC(SECOND.x));
                position += SECOND.x;
                count++;
                field_802F18C2 |= 4;
            }
            if (count)
                position /= count;
            position *= 256;
            if ((field_802F18C2 != 0) & !playing) {
                playing = 1;
                sfx_play_tagged(0x144, 9, 0, &sound.trigger);
            } else if (field_802F18C2) {
                UPDATE_SOUND();
            } else if (playing) {
                playing = 0;
                sfx_stop_descriptor(0x144);
            }
            if (FIRST.field3C > 6)
                BURST(FIRST);
            if (SECOND.field3C > 6)
                BURST(SECOND);
            if (FIRST.field3C != 6)
                FIRST.field3C = 0;
            if (SECOND.field3C != 6)
                SECOND.field3C = 0;
            ticks = *sequence++;
            more = *sequence++;
            while (ticks-- > 0) {
                if (field_802F18C2)
                    UPDATE_SOUND();
                controller_wait(2);
            }
        }
        controller_wait(2);
    }
}
