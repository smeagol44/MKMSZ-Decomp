#include "actors.h"
#include "restart.h"
extern int strike_test_contact(int id, int mode);
extern int *field_800AF340[];
void enemy_restart_if_strike_connects(u16 index, Process entry)
{
    if ((u16)strike_test_contact(field_800AF340[g_current_controller->actor->field78][index], 1) != 0x4000) {
        byte *stack;
        SAVE_ENTRY();
        g_current_controller->saved_entry = entry;
        stack = (byte *)g_current_controller + 0x620;
        g_current_controller->sp = stack;
        g_current_controller->saved = stack;
        g_current_controller->entry = entry;
        func_8007CB84(&g_current_controller->entry);
    }
}
