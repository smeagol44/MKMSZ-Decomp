#include "actors.h"

extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_wait(int ticks);
extern void controller_exit_current(void);
extern int frame_hold_count;
extern int gameplay_hold;
extern short gameplay_started;

void demo_enable_gameplay(void) {
    controller_wait(8);
    while (controller_find_masked(0x101, 0xFFFF))
        controller_wait(2);
    while (frame_hold_count > 0)
        controller_wait(2);
    gameplay_hold = 0;
    gameplay_started = 1;
    controller_exit_current();
}
