#include "action_calls.h"
#include "restart.h"
extern Controller *boss_controller;
extern int player_experience, field_8009F7C0[];
extern void fighter_run_defeat(void);
void fighter_check_defeat(void)
{
    Controller *c = g_current_controller;
    int reward;
    u16 kind;
    if (c == g_player_controller || c->health) return;
    kind = c->actor->kind;
    if ((kind != 18) & (kind != 28)) {
        if (c == boss_controller) boss_controller = 0;
        reward = field_8009F7C0[c->actor->kind];
        c->action = 0x502;
        player_experience += reward * 12 >> 8;
        if ((u32)(c->type - 2) < 2) saved_entries[saved_entry_count++] = c->saved_entry;
        {
            byte *stack = (byte *)g_current_controller + 0x620;
            g_current_controller->saved_entry = fighter_run_defeat;
            g_current_controller->sp = stack;
            g_current_controller->saved = stack;
            g_current_controller->entry = fighter_run_defeat;
            func_8007CB84(&g_current_controller->entry);
        }
    }
}
