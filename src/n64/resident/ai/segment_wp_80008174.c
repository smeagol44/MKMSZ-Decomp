#include "actors.h"
#include "restart.h"
extern int strike_query(int id, int mode);
extern int *strike_lists_by_kind[];
void enemy_restart_if_strike_connects(u16 index, Process entry)
{
    if ((u16)strike_query(strike_lists_by_kind[g_current_controller->actor->kind][index], 1) != 0x4000) {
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
