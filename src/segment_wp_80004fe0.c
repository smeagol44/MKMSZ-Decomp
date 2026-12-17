#include "actors.h"
#include "restart.h"
extern short field_802E7DE8, difficulty;
extern void controller_wait(int), func_8000B830(void);
extern void func_80004E9C(void), func_80005104(void);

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

void func_80004FE0(void)
{
    Controller *c;
    if (field_802E7DE8) {
        controller_wait(1);
        func_8000B830();
    }
    c = g_current_controller;
    if (difficulty + c->field6D0 < 4 && !(c->field6BC & 0x10))
        RESUME_FROM(c, func_80004E9C)
    else
        RESUME_FROM(c, func_80005104)
}
