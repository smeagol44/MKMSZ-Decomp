#include "actors.h"
extern Actor *player_actor;
extern u16 field_800BF2EC;
extern u16 field_800BF2EE;
u16 input_action_buttons(Actor *a) {
    u16 v;
    if (a != player_actor) v = *(volatile u16 *)&field_800BF2EC;
    else v = *(volatile u16 *)&field_800BF2EE;
    return v & 0xFC;
}
