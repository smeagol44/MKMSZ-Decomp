#include "input_history.h"

extern void input_drop_press(int, void *);
extern void controller_exit_current(void);
extern short field_802ECE18;
extern u16 field_8009A8D2;
extern byte field_802C0CF8[];

void input_second_press_button_4(void)
{
    u16 *p = &field_8009A8D2;
    *p -= 12;
    if ((u16)field_802ECE18 == 1) input_drop_press(4, field_802C0CF8);
    input_handle_button_event(4, field_802C0CF8, 1, 1);
    controller_exit_current();
}
