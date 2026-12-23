#include "player_input.h"
extern int *field_800AF340[];
extern u16 strike_query(int a, u16 b);

short strike_query_index(u16 index)
{
    if (strike_query(field_800AF340[g_current_controller->actor->kind][index], 0) == 0x4000)
        return (short)index;
    return -1;
}
