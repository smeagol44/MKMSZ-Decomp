#include "player_input.h"
extern void controller_wait(int ticks);

/* Compare each sample with the dispatcher's entry sample at +688.
 * A negative index suppresses further checks, but sampling continues. */
int func_8002B948(u16 count, int index)
{
    int sample;
    do {
        controller_wait(1);
        if (index >= 0)
            index = func_8002B0F8(index);
        sample = func_8002B9D4();
        g_current_controller->arg0 = sample;
        if (sample != g_current_controller->field688)
            return 0x8000;
    } while (--count);
    return 0x4000;
}
