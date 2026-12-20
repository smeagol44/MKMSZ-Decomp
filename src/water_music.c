#include "action_calls.h"

extern short field_800A5FA6;
extern byte field_802C1870[];
extern void func_800649F8(void);
extern void func_8007FCBC(signed char value);
extern void func_80080A88(int id, int arg, int extra);
extern void func_80081148(int);

static inline void play_track(int id)
{
    int level;

    *(int *)field_802C1870 = 0x100;
    field_802C1870[11] = 1;
    func_80080A88(id, 1, (int)field_802C1870);
    level = 127;
    func_8007FCBC(field_800A5FA6 * level-- / 100);
    controller_wait(0x2A30);
    /* The branch tests the old value. The final iteration scales -1. */
    do {
        func_8007FCBC(level * field_800A5FA6 / 100);
        controller_wait(2);
    } while (level-- >= 0);
    func_80081148(1);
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
