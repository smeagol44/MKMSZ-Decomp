#include "player_input.h"
extern void controller_wait(int ticks);

/* Compare each sample with the dispatcher's entry sample at +688.
 * A negative index suppresses further checks, but sampling continues. */
int combo_wait_for_press(u16 count, int index)
{
    int sample;
    do {
        controller_wait(1);
        if (index >= 0)
            index = strike_query_index(index);
        sample = input_history_peek_previous();
        g_current_controller->arg0 = sample;
        if (sample != g_current_controller->field688)
            return 0x8000;
    } while (--count);
    return 0x4000;
}
