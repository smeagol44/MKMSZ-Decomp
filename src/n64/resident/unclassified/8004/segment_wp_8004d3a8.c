#include "actors.h"
extern void controller_wait(int ticks);
extern void fighter_show_in_front(void);
extern int action_run_strike_window(int, int, int, int, int, int);
extern byte *animation_select_stream(u16 bank, short index);
extern void action_begin(Actor *actor);
extern void action_run_recovery(u16 action, u16 ticks);
extern void combo_run(int);
extern byte field_800A1150[];
extern int field_800A1060[];
extern short D_802909E6;
static inline int is_zero(short x) { return x == 0; }
void player_punch_combo(void)
{
    Actor *a = g_current_controller->actor;
    int ok;
    int b;

    action_begin(a);
    b = field_800A1150[a->field78];
    do { ok = 1; } while (0);
    if (b & 0x80) {
        g_current_controller->stream = animation_select_stream(1, b & 0x7F);
    } else {
        g_current_controller->stream = animation_select_stream(0, b & 0x7F);
    }
    if ((u16)action_run_strike_window(2, 1, 0x10A, 0xFFFF, 5, 15) == 0x8000) {
        fighter_show_in_front();
        if (field_800A1060[a->field78] && (ok & is_zero(D_802909E6))) {
            combo_run(field_800A1060[a->field78]);
        } else {
            g_current_controller->action = 0x60A;
            controller_wait(10);
        }
    }
    action_run_recovery(0x60A, 3);
}
