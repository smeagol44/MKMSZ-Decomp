#include "action_calls.h"

extern short field_800A5FA6;
extern byte field_802C1870[];
extern void func_800649F8(void);
extern void wess_queue_music_level(signed char value);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern void wess_stop_tag(int);

static inline void play_track(int id)
{
    int level;

    *(int *)field_802C1870 = 0x100;
    field_802C1870[11] = 1;
    wess_play_tagged_event_with_params(id, 1, (int)field_802C1870);
    level = 127;
    wess_queue_music_level(field_800A5FA6 * level-- / 100);
    controller_wait(0x2A30);
    /* The branch tests the old value. The final iteration scales -1. */
    do {
        wess_queue_music_level(level * field_800A5FA6 / 100);
        controller_wait(2);
    } while (level-- >= 0);
    wess_stop_tag(1);
    controller_wait(2);
}

void water_alternate_music_tracks(void)
{
    func_800649F8();
    for (;;) {
        play_track(0x227);
        play_track(0x226);
    }
}
