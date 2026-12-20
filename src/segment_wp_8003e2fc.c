#include "actors.h"
extern void func_80008B48(void);
extern void func_8000B830(void);
extern int func_80015F80(int);
extern void controller_wait(int ticks);
extern byte *animation_select_stream(u16 bank, short index);
extern int animation_advance(byte *);
extern void func_80031EF0(Actor *actor);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);

void func_8003E2FC(void)
{
    int dist = func_80015F80(300) + 100;
    int i;
    func_80031EF0(g_current_controller->actor);
    dist <<= 8;
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->actor->x = g_player_controller->actor->x + dist;
    else
        g_current_controller->actor->x = g_player_controller->actor->x - dist;
    if (g_current_controller->actor->x < 0x5D00)
        g_current_controller->actor->x += 0x32000;
    if (g_current_controller->actor->x > 0x333CB)
        g_current_controller->actor->x -= 0x32000;
    animation_select_stream(1, 13);
    gameplay_sfx_wrapper(0xF7, 0, func_80064FA4());
    for (i = 0; i < 16; i++) {
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(1);
        if (i >= 6)
            func_80008B48();
    }
    func_8000B830();
}
