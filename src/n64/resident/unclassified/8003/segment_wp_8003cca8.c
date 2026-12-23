#include "actors.h"
extern Actor *second_fighter_actor;
extern u16 input_action_buttons(Actor *a);
u16 input_buttons_equal(Actor *a, int x, int y) {
    int want = x;
    if (a == second_fighter_actor) want = y;
    if ((u16)want == input_action_buttons(a)) return 0x8000;
    return 0x4000;
}
