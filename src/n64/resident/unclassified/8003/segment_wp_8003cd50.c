#include "actors.h"
extern Actor *player_actor;
extern u16 second_pad_buttons;
extern u16 player_buttons;
u16 input_action_buttons(Actor *a) {
    u16 v;
    if (a != player_actor) v = *(volatile u16 *)&second_pad_buttons;
    else v = *(volatile u16 *)&player_buttons;
    return v & 0xFC;
}
