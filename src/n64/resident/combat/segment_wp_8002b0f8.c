#include "player_input.h"
extern int *strike_lists_by_kind[];
extern u16 strike_query(int a, u16 b);

short strike_query_index(u16 index)
{
    if (strike_query(strike_lists_by_kind[g_current_controller->actor->kind][index], 0) == 0x4000)
        return (short)index;
    return -1;
}
