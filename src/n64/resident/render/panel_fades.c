#include "draw_brightness.h"
#include "actors.h"

extern void controller_exit_current(void);
extern void controller_wait(int ticks);

void panel_fade_out(void) {
    int i;
    u16 *p;
    u16 *base = draw_brightness_table;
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

void panel_fade_in(void)
{
    int i;
    for (;;) {
        for (i = 0; i < BRIGHTNESS_COUNT; i++) {
            if (draw_brightness_table[i] < BRIGHTNESS_FULL)
                draw_brightness_table[i] += BRIGHTNESS_STEP;
            else
                controller_exit_current();
        }
        controller_wait(2);
    }
}
