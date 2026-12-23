#include "action_calls.h"
#include "restart.h"
/* Character-indexed process table read at 80008F08 and 800093D8. */
extern Process field_8009A73C[];
extern int func_80008650(void);
extern void func_80006854(void), func_80008394(void), func_80009FBC(void);
extern void func_800082B4(void), func_80006B7C(void), func_80004F78(void);

/* Horizontal distance between the current and player actors, in whole units. */
#define PLAYER_WITHIN(n)                                                                      \
    (((g_current_controller->actor->x >> 8) - (g_player_controller->actor->x >> 8)) >= 0      \
         ? ((g_current_controller->actor->x >> 8) - (g_player_controller->actor->x >> 8)) < (n) \
         : ((g_player_controller->actor->x >> 8) - (g_current_controller->actor->x >> 8)) < (n))

void func_80008EC4(void)
{
    if (func_80008650() <= 0) {
        if ((*(u32 *)&g_current_controller->trait_flags & 0x08100000) == 0x08100000) {
            Process p = field_8009A73C[g_current_controller->actor->kind];
            if (!p)
                RESUME_WITH_TARGET(func_800082B4)
            else
                p();
        }
        if (PLAYER_WITHIN(120)) {
            if (g_current_controller->trait_flags & 0x800) RESUME_WITH_TARGET(func_800082B4);
            RESUME_WITH_TARGET(func_80006B7C);
        }
        if (PLAYER_WITHIN(380)) {
            if (PLAYER_WITHIN(280)) {
                /* The int view only keeps GCC from cross-jumping this call
                 * into the identical fallback below. The original keeps both. */
                ((int (*)(int))controller_wait)(1);
                goto done;
            }
            if (g_current_controller->trait_flags & 0x10) RESUME_WITH_TARGET(func_800082B4);
            RESUME_WITH_TARGET(func_800069B0);
        }
        if (PLAYER_WITHIN(530)) {
            if (g_current_controller->trait_flags & 0x10) RESUME_WITH_TARGET(func_800082B4);
            RESUME_WITH_TARGET(func_80004F78);
        }
        {
            Process p = field_8009A73C[g_current_controller->actor->kind];
            if (!p)
                controller_wait(1);
            else
                p();
        }
    }
done:
    g_current_controller->args[6] = g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

/* Keep the second distance test and its distinct restart path, even
 * though a stationary pair outside the first range also fails the second. */
void func_80009DAC(void)
{
    if (PLAYER_WITHIN(289)) {
        RESUME_WITH_TARGET(func_80008394);
    } else if (g_current_controller->actor->kind == 3 || (g_current_controller->trait_flags & 0x10)) {
        RESUME_WITH_TARGET(func_80008394);
    } else if (PLAYER_WITHIN(273)) {
        func_80006854();
    } else {
        RESUME_WITH_TARGET(func_80009FBC);
    }
}
