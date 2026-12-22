#include "actors.h"
extern Actor *actor_802E83DC;
extern u16 input_action_buttons(Actor *a);
u16 input_buttons_equal(Actor *a, int x, int y) {
    int want = x;
    if (a == actor_802E83DC) want = y;
    if ((u16)want == input_action_buttons(a)) return 0x8000;
    return 0x4000;
}
