#include "actors.h"

/* Unlike animation_rate_init, neither period setter primes the timer. */
void func_80030298(void)
{
    g_current_controller->field6A6 = 3;
}

void func_800302AC(void)
{
    g_current_controller->field6A6 = 6;
}

void func_800302C0(void)
{
    g_current_controller->args[6] = (u32)g_current_controller->field63C;
}

void func_800302D4(void)
{
    g_current_controller->args[6] = (u32)g_current_controller->field648;
}
