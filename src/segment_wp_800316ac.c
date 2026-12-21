#include "actors.h"
#include "paired_animation.h"

extern int animation_advance(byte *);
extern void controller_wait(int);

/* Full halfword comparison. The script terminator returns 0x4002,
 * so it still costs one wait and does not end this count. */
void animation_advance_counted(u16 delay, u16 count)
{
    do {
        if ((animation_advance((byte *)g_current_controller->actor) & 0xFFFF) == 2) break;
        controller_wait(delay);
    } while (--count);
}
