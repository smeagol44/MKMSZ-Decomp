#include "action_calls.h"

extern short music_volume;
extern byte music_track_params[];
extern void sfx_stop_all(void);
extern void wess_queue_music_level(signed char value);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern void wess_stop_tag(int);

static inline void play_track(int id)
{
    int level;

    *(int *)music_track_params = 0x100;
    music_track_params[11] = 1;
    wess_play_tagged_event_with_params(id, 1, (int)music_track_params);
    level = 127;
    wess_queue_music_level(music_volume * level-- / 100);
    controller_wait(0x2A30);
    /* The branch tests the old value. The final iteration scales -1. */
    do {
        wess_queue_music_level(level * music_volume / 100);
        controller_wait(2);
    } while (level-- >= 0);
    wess_stop_tag(1);
    controller_wait(2);
}

void water_alternate_music_tracks(void)
{
    sfx_stop_all();
    for (;;) {
        play_track(0x227);
        play_track(0x226);
    }
}
