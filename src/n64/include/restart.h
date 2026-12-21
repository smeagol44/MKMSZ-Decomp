/* Include after actors.h. GCC 2.7.2 schedules the sequence differently
 * with a do/while wrapper. Use the macros as complete statements in braces. */
extern u32 saved_entry_count;
extern Process saved_entries[];
extern void func_8007CB84(Process *, ...);

/* The restart assembly consumes a0. Some sites also put the target in a1.
 * Keep these paths separate. The saved entry write may alias the global. */
#define SAVE_ENTRY()                                                                          \
    {                                                                                         \
        if ((u32)(g_current_controller->type - 2) < 2)                                        \
            saved_entries[saved_entry_count++] = g_current_controller->saved_entry;           \
    }
#define RESTART(target, call)                                                                 \
    {                                                                                         \
        byte *stack;                                                                          \
        SAVE_ENTRY();                                                                         \
        stack = (byte *)g_current_controller + 0x620;                                         \
        g_current_controller->saved_entry = (target);                                         \
        g_current_controller->sp = stack;                                                     \
        g_current_controller->saved = stack;                                                  \
        g_current_controller->entry = (target);                                               \
        call;                                                                                 \
    }
#define RESUME(target) RESTART(target, func_8007CB84(&g_current_controller->entry))
#define RESUME_WITH_TARGET(target)                                                            \
    RESTART(target, func_8007CB84(&g_current_controller->entry, target))
