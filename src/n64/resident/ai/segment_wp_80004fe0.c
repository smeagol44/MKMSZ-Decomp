#include "actors.h"
#include "restart.h"
extern short floor_ice_active, difficulty;
extern void controller_wait(int), enemy_end_action(void);
extern void enemy_act_pursue_with_jump(void), enemy_pursue_and_choose(void);

#define RESUME_FROM(c, target)                                                                \
    {                                                                                         \
        byte *stack;                                                                          \
        if ((u32)(c->type - 2) < 2) saved_entries[saved_entry_count++] = c->saved_entry;      \
        stack = (byte *)g_current_controller + 0x620;                                         \
        g_current_controller->saved_entry = (target);                                         \
        g_current_controller->sp = stack;                                                     \
        g_current_controller->saved = stack;                                                  \
        g_current_controller->entry = (target);                                               \
        func_8007CB84(&g_current_controller->entry, target);                                  \
    }

void enemy_pursue(void)
{
    Controller *c;
    if (floor_ice_active) {
        controller_wait(1);
        enemy_end_action();
    }
    c = g_current_controller;
    if (difficulty + c->difficulty_bias < 4 && !(c->trait_flags & 0x10))
        RESUME_FROM(c, enemy_act_pursue_with_jump)
    else
        RESUME_FROM(c, enemy_pursue_and_choose)
}
