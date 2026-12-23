#include "input_history.h"

extern void input_drop_press(int, void *);
extern void controller_exit_current(void);
extern short field_802ECE18;
extern int field_8009A94C;
extern byte field_802C0CF8[];

void input_second_press_button_5(void)
{
    int *p = &field_8009A94C;
    *p -= 8;
    if ((u16)field_802ECE18 == 1) input_drop_press(5, field_802C0CF8);
    input_handle_button_event(5, field_802C0CF8, 1, 1);
    controller_exit_current();
}
