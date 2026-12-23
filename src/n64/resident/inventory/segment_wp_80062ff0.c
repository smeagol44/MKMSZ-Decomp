#include "actors.h"
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern void draw_ui_texture(byte *, int, int, int, int);
extern byte field_800B1B28[];
extern int start_continues[];

/* The entry argument is a one-based tier. The icon strip starts one
 * word later at 800A5FB0 and uses zero-based indexes. */
void show_new_power(void)
{
    int tick;
    for (tick = 0; tick < 80; tick++) {
        draw_ui_texture(field_800B1B28, start_continues[g_current_controller->field680], 0x90, 0x1E, 0);
        controller_wait(1);
    }
    controller_exit_current();
}
