#include "draw_brightness.h"
#include "actors.h"
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
void panel_fade_out(void) {
    int i;
    u16 *p;
    u16 *base = field_800C1F80;
    for (;;) {
        i = 0;
        p = base;
        for (; i < BRIGHTNESS_COUNT; i++, p++) {
            if (*p) *p -= BRIGHTNESS_STEP;
            else controller_exit_current();
        }
        controller_wait(2);
    }
}

