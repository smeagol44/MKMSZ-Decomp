#include "action_calls.h"

/* Earth player action installed at 802F3594. */
void earth_wait_forever(void)
{
    for (;;)
        controller_wait(60);
}
