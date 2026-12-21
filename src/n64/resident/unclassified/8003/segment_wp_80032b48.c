#include "actors.h"
extern void controller_wait(int);
extern byte *animation_select_stream(u16, short);
extern int animation_advance(byte *);
extern Controller *func_80031D00(void);
extern void func_80031EF0(Actor *);
extern void actor_restore_normal_input(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);
extern int random_permille(int);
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
        sound = (-(random_permille(500) != 0x8000) & 0x37) | 0x36;
        gameplay_sfx_wrapper(sound, 0, func_80064FA4());
    }
    animation_select_stream(0, 0x1A);
    actor_restore_normal_input();
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
}
