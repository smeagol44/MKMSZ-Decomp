#include "draw_brightness.h"
#include "actors.h"

void controller_exit_current(void);
void controller_wait(int ticks);

void draw_set_brightness(short v)
{
    int i;
    for (i = 0; i < BRIGHTNESS_COUNT; i++) draw_brightness_table[i] = v;
}

void stage_fade_out(void)
{
    int i;
    for (;;) {
        for (i = 0; i < BRIGHTNESS_COUNT; i++) {
            if (draw_brightness_table[i] != 0)
                draw_brightness_table[i] -= BRIGHTNESS_STEP;
            else
                controller_exit_current();
        }
        controller_wait(2);
    }
}

void stage_fade_in(void)
{
    int i;
    draw_set_brightness(0);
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
