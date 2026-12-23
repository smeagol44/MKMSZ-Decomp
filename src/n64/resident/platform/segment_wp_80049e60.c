#include "actors.h"

extern u32 input_history_step_back(u32 *index, u32 *table);
extern u32 input_history_press_ring(u32 **out);
extern u32 input_history_release_ring(u32 **out);
extern u16 actor_history_side(Actor *a);
extern u16 input_test_extra_buttons(Actor *a, u16 x, u16 y);
extern volatile u32 field_802C0CE8;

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
    now = field_802C0CE8;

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
