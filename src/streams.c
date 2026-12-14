#include "actors.h"
extern byte *func_8002FE54(u16, short);
extern void func_80031070(u16);
extern int animation_advance(byte *);

void func_80030484(short index)
{
    func_8002FE54(0, index);
    animation_advance((byte *)g_current_controller->actor);
}

void func_80030E98(u16 ticks, short index)
{
    func_8002FE54(0, index);
    func_80031070(ticks);
}

void func_80030ED4(u16 ticks, short index)
{
    func_8002FE54(1, index);
    func_80031070(ticks);
}

void func_80030F10(u16 words, short index)
{
    func_8002FE54(0, index);
    g_current_controller->stream += words * 4;
    animation_advance((byte *)g_current_controller->actor);
}

void func_80030FB0(u16 words, short index)
{
    func_8002FE54(1, index);
    g_current_controller->stream += words * 4;
    animation_advance((byte *)g_current_controller->actor);
}

void func_80031C7C(void)
{
    func_8002FE54(0, 5);
    func_80031070(2);
}

void func_8005BC54(u16 ticks)
{
    func_8002FE54(0, 35);
    func_80031070(ticks);
}
