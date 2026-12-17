#include "actors.h"
extern int func_80015F80(unsigned int n);
extern void func_800328FC(Actor *actor);
void func_80007914(u16 *table) {
    ((void (**)(void))table)[func_80015F80(table[1]) & 0xFFFF]();
    func_800328FC(g_current_controller->actor);
}
