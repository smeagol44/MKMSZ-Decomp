#include "input_history.h"

extern void input_drop_press(int, void *);
extern void controller_exit_current(void);
extern short game_mode;
extern int field_8009A94C;
extern byte second_press_ring[];

void input_second_press_button_2(void)
{
    int *p = &field_8009A94C;
    *p += 8;
    if ((u16)game_mode == 1) input_drop_press(2, second_press_ring);
    input_handle_button_event(2, second_press_ring, 1, 1);
    controller_exit_current();
}
