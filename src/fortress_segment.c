/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern void func_80034578(void);
extern void func_80034658(void);

void func_802F0D40(void)
{
    Actor *temp_v1;

    actor_clear_motion(g_current_controller->actor);
    func_80034578();
    func_80034658();
    temp_v1 = g_current_controller->actor;
    temp_v1->flags |= 0x100;
    if (g_current_controller->action != 0x303)
{
        func_8002FE54(0U, 0x21);
        func_80031070(4U);
    }
    g_current_controller->action = 0x303;
    func_8002FE54(0U, 0);
    func_80031070(6U);
}
