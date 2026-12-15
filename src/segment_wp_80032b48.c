#include "actors.h"
extern void controller_wait(int);
extern byte *func_8002FE54(u16, short);
extern int animation_advance(byte *);
extern Controller *func_80031D00(void);
extern void func_80031EF0(Actor *);
extern void func_80032CF4(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);
extern int func_80016008(int);
extern short D_802ECD80;

void func_80032B48(void)
{
    Controller *c;
    int sound;
    g_current_controller->action = 0x304;
    c = func_80031D00();
    if (c && (c->field6BC & 0x200)) func_80031EF0(g_current_controller->actor);
    if (D_802ECD80) gameplay_sfx_wrapper(0xE9, 0, func_80064FA4());
    else {
        sound = (-(func_80016008(500) != 0x8000) & 0x37) | 0x36;
        gameplay_sfx_wrapper(sound, 0, func_80064FA4());
    }
    func_8002FE54(0, 0x1A);
    func_80032CF4();
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
}
