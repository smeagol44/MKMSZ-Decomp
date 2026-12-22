#include "player_input.h"
extern int *field_800AF340[];
extern u16 strike_test_contact(int a, u16 b);

short func_8002B0F8(u16 index)
{
    if (strike_test_contact(field_800AF340[g_current_controller->actor->field78][index], 0) == 0x4000)
        return (short)index;
    return -1;
}
