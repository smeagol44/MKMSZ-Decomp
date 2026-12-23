#include "actors.h"

extern void controller_exit_current(void);

void input_release_button_10(void)
{
    volatile int count;
    count += 1;
    controller_exit_current();
}
