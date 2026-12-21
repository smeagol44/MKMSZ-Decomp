#include "actors.h"
extern void controller_wait(int ticks);
extern void func_8002B74C(void);
extern int func_8002E978(int, int, int, int, int, int);
extern byte *animation_select_stream(u16 bank, short index);
extern void func_80032880(Actor *actor);
extern void func_800338E8(u16 action, u16 ticks);
extern void func_8004D4C0(int);
extern byte field_800A1150[];
extern int field_800A1060[];
extern short D_802909E6;
static inline int is_zero(short x) { return x == 0; }
void func_8004D3A8(void)
{
    Actor *a = g_current_controller->actor;
    int ok;
    int b;

    func_80032880(a);
    b = field_800A1150[a->field78];
    do { ok = 1; } while (0);
    if (b & 0x80) {
        g_current_controller->stream = animation_select_stream(1, b & 0x7F);
    } else {
        g_current_controller->stream = animation_select_stream(0, b & 0x7F);
    }
    if ((u16)func_8002E978(2, 1, 0x10A, 0xFFFF, 5, 15) == 0x8000) {
        func_8002B74C();
        if (field_800A1060[a->field78] && (ok & is_zero(D_802909E6))) {
            func_8004D4C0(field_800A1060[a->field78]);
        } else {
            g_current_controller->action = 0x60A;
            controller_wait(10);
        }
    }
    func_800338E8(0x60A, 3);
}
