#include "actors.h"
extern Actor *actor_802E83DC;
extern u16 func_8003CD50(Actor *a);
u16 func_8003CCA8(Actor *a, int x, int y) {
    int want = x;
    if (a == actor_802E83DC) want = y;
    if ((u16)want == func_8003CD50(a)) return 0x8000;
    return 0x4000;
}
