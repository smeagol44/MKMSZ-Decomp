#include "actors.h"
extern void controller_exit_current(void);
extern void controller_wait(int ticks);

void earth_hold_object_word(void)
{
    *(int *)(g_current_controller->arg0 + 0x44) = 10;
    while ((short)(*(int *)&g_current_controller->arg1)--)
        controller_wait(2);
    *(int *)(g_current_controller->arg0 + 0x44) = 0;
    controller_exit_current();
}
