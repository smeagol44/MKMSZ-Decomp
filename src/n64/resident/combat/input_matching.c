/* Matching button masks and recorded input sequences. */
#include "actors.h"

extern Actor *player_actor;
extern u16 second_pad_buttons;
extern u16 player_buttons;
extern Actor *second_fighter_actor;
extern u16 input_action_buttons(Actor *a);
extern u32 input_history_step_back(u32 *index, u32 *table);
extern u32 input_history_press_ring(u32 **out);
extern u32 input_history_release_ring(u32 **out);
extern u16 actor_history_side(Actor *a);
extern u16 input_test_extra_buttons(Actor *a, u16 x, u16 y);
extern volatile u32 game_clock;

u16 input_buttons_equal(Actor *a, int x, int y) {
    int want = x;
    if (a == second_fighter_actor) want = y;
    if ((u16)want == input_action_buttons(a)) return 0x8000;
    return 0x4000;
}

u16 input_action_buttons(Actor *a) {
    u16 v;
    if (a != player_actor) v = *(volatile u16 *)&second_pad_buttons;
    else v = *(volatile u16 *)&player_buttons;
    return v & 0xFC;
}

int combo_match_history(u16 x, u16 y, u16 *list)
{
    u16 now;
    u32 r = 0;
    u16 facing;
    u16 count;
    u32 key;
    u32 *table;
    u32 index;
    u32 n, c;
    Actor *a;

    a = g_current_controller->actor;
    now = game_clock;

    if (input_test_extra_buttons(a, x, y) == 2)
        return 0x4000;
    count = *list++;
    if (count == 0)
        return 0x8000;
    facing = actor_history_side(g_current_controller->actor);
    if (*list >= 6)
        index = input_history_release_ring(&table);
    else
        index = input_history_press_ring(&table);
    if (facing == 0x4000)
        list += 6;
    n = now;
    c = count;
    for (;;) {
        key = *list++;
        if (key == 0) {
            if (n - (u16)r > c)
                return 0x4000;
            return 0x8000;
        }
        r = input_history_step_back(&index, table);
        if (key != (r >> 16))
            return 0x4000;
    }
}
