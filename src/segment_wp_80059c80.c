#include "actors.h"
extern void controller_wait(int ticks);
extern void func_80059BEC(void);
extern int func_80059D6C(void);

void func_80059C80(short count)
{
    Actor *actor = g_current_controller->actor;
    short i;

    do {
        actor->x += 0x300;
        i = 3;
        do {
            controller_wait(1);
            if ((u16)func_80059D6C() == 0x8000) {
                func_80059BEC();
            }
        } while (--i > 0);
        actor->x -= 0x300;
        i = 3;
        do {
            controller_wait(1);
            if ((u16)func_80059D6C() == 0x8000) {
                func_80059BEC();
            }
        } while (--i > 0);
    } while (--count > 0);
}
