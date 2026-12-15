#include "actors.h"

void func_8000B7A8(u16 value)
{
    if (*(u16 *)g_current_controller->arg0 == value) g_current_controller->args[1]++;
    g_current_controller->arg0 += 2;
}
