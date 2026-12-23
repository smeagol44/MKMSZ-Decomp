#include "input_history.h"

extern void input_drop_press(int, void *);
extern void controller_exit_current(void);
extern short game_mode;
extern u16 field_8009A8D2;
extern byte second_press_ring[];

void input_second_press_button_1(void)
{
    u16 *p = &field_8009A8D2;
    *p += 12;
    if ((u16)game_mode == 1) input_drop_press(1, second_press_ring);
    input_handle_button_event(1, second_press_ring, 1, 1);
    controller_exit_current();
}
