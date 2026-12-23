#include "actors.h"
#include "restart.h"
extern void combo_finish(void);
extern int fighter_is_low(void);
extern int controller_is_player(void);
extern void enemy_play_block_then_exit(void);
extern void func_80028F3C(void);

void reaction_block_return(void)
{
    Controller *c;
    g_current_controller->combo_hits = 0;
    g_current_controller->hit_streak = 0;
    g_current_controller->xp_tally = 0;
    combo_finish();
    if ((u16)controller_is_player() == 0x4000) {
        RESUME_WITH_TARGET(enemy_play_block_then_exit);
        return;
    }
    if ((u16)fighter_is_low() == 0x8000) {
        c = g_current_controller;
        c->request = 0x14;
        if ((u32)(c->type - 2) < 2)
            saved_entries[saved_entry_count++] = c->saved_entry;
    } else {
        c = g_current_controller;
        c->request = 0x15;
        if ((u32)(c->type - 2) < 2)
            saved_entries[saved_entry_count++] = c->saved_entry;
    }
    {
        byte *stack;
        stack = (byte *)g_current_controller + 0x620;
        g_current_controller->saved_entry = func_80028F3C;
        g_current_controller->sp = stack;
        g_current_controller->saved = stack;
        g_current_controller->entry = func_80028F3C;
        func_8007CB84(&g_current_controller->entry, func_80028F3C);
    }
}
