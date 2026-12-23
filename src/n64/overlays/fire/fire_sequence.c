#include "action_calls.h"
#include "trigger_switch.h"
#include "fire.h"

extern byte music_track_params[];
extern signed char field_802C187B;
extern Trigger *scene_trigger;
extern void effect_burst_pair_in_box(int, int, int, int, int);
extern void sfx_stop_all(void);
extern void sfx_play_panned(int, int, int), sfx_stop_descriptor(int);
extern signed char sfx_pan_at_world_x(int), sfx_pan_at_fixed_x(int);
extern void wess_play_tagged_event_with_params(int, int, int);

#define FIRST fire_emitter_first
#define SECOND fire_emitter_second
#define BURST(p) effect_burst_pair_in_box(((p).x - 16) * 256, ((p).x + 16) * 256, \
                               ((p).y - 32) * 256, (p).y * 256, 9)
#define START(p, i) \
    (p).x = scene_trigger[fire_jet_triggers[i]].x; \
    (p).y = scene_trigger[fire_jet_triggers[i]].y; \
    (p).z = scene_trigger[fire_jet_triggers[i]].z; \
    (p).attempts = 6
#define UPDATE_SOUND() do { \
    short distance; \
    sound.trigger.pan = sfx_pan_at_fixed_x(position); \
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

    fire_active_jets = 0;
    fire_jet_count = 0;
    playing = 0;
    sfx_stop_all();
    *(int *)music_track_params = 0x100;
    field_802C187B = 1;
    wess_play_tagged_event_with_params(0x22D, 1, (int)music_track_params);
    sequence = 0;
    for (;;) {
        if (!fire_jet_count) {
            fire_active_jets = 0;
            sequence = 0;
            more = 0;
            if (playing) {
                playing = 0;
                sfx_stop_descriptor(0x144);
            }
            if (!fire_flame_cycle_enabled) {
                if (FIRST.attempts)
                    BURST(FIRST);
                FIRST.attempts = 0;
                if (SECOND.attempts)
                    BURST(SECOND);
                SECOND.attempts = 0;
            }
        } else {
            fire_active_jets = 0;
            if (!more) {
                if (fire_jet_count == 1)
                    sequence = fire_jet_steps_1;
                else if (fire_jet_count == 2)
                    sequence = fire_jet_steps_2;
                else
                    sequence = fire_jet_steps_3;
            }
            FIRST.attempts++;
            SECOND.attempts++;
            position = 0;
            count = 0;
            if (*sequence++) {
                START(FIRST, 0);
                controller_wait(10);
                sfx_play_panned(0x142, 0, sfx_pan_at_world_x(FIRST.x));
                position += FIRST.x;
                count++;
                fire_active_jets |= 1;
            }
            if (*sequence++) {
                count++;
                if (!FIRST.attempts) {
                    START(FIRST, 1);
                    x = FIRST.x;
                    position += x;
                } else {
                    START(SECOND, 1);
                    x = SECOND.x;
                    position += x;
                }

                controller_wait(10);
                sfx_play_panned(0x142, 0, sfx_pan_at_world_x(x));
                fire_active_jets |= 2;
            }
            if (*sequence++) {
                START(SECOND, 2);
                controller_wait(10);
                sfx_play_panned(0x142, 0, sfx_pan_at_world_x(SECOND.x));
                position += SECOND.x;
                count++;
                fire_active_jets |= 4;
            }
            if (count)
                position /= count;
            position *= 256;
            if ((fire_active_jets != 0) & !playing) {
                playing = 1;
                sfx_play_tagged(0x144, 9, 0, &sound.trigger);
            } else if (fire_active_jets) {
                UPDATE_SOUND();
            } else if (playing) {
                playing = 0;
                sfx_stop_descriptor(0x144);
            }
            if (FIRST.attempts > 6)
                BURST(FIRST);
            if (SECOND.attempts > 6)
                BURST(SECOND);
            if (FIRST.attempts != 6)
                FIRST.attempts = 0;
            if (SECOND.attempts != 6)
                SECOND.attempts = 0;
            ticks = *sequence++;
            more = *sequence++;
            while (ticks-- > 0) {
                if (fire_active_jets)
                    UPDATE_SOUND();
                controller_wait(2);
            }
        }
        controller_wait(2);
    }
}
