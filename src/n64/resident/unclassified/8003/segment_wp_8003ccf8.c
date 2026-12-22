#include "actors.h"
extern Actor *actor_802E83DC;
extern u16 input_action_buttons(void);
int input_test_extra_buttons(Actor *a, u16 m1, u16 m2)
{
    u16 mask = m1;
    if (a == actor_802E83DC)
        mask = m2;
    if (~mask & input_action_buttons())
        return 2;
    return 1;
}
