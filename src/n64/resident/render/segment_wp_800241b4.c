#include "draw_brightness.h"
#include "actors.h"
void controller_exit_current(void);
void controller_wait(int ticks);
void panel_fade_in(void)
{
    int i;
    for (;;) {
        for (i = 0; i < BRIGHTNESS_COUNT; i++) {
            if (field_800C1F80[i] < BRIGHTNESS_FULL)
                field_800C1F80[i] += BRIGHTNESS_STEP;
            else
                controller_exit_current();
        }
        controller_wait(2);
    }
}
