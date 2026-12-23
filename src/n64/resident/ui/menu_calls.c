#include "input_history.h"

extern void input_drop_press(int, void *);
extern void controller_exit_current(void);
extern short field_802ECE18;
extern int field_8009A9C4;
extern u32 field_8009A8EC;
extern byte field_802C1018[], field_802ECDA0[], field_801AF3B0[];
extern byte field_802C0CF8[], field_802C0C20[], field_800EEBC0[];

/* Each callback has a separate entry point. Only the first two groups
 * and part of the third explicitly call 80028564 after dispatch. */
void input_release_button_0(void)
{
    input_handle_button_event(0, field_802C1018, 0, 0);
    controller_exit_current();
}

void input_release_button_1(void)
{
    input_handle_button_event(1, field_802C1018, 0, 0);
    controller_exit_current();
}

void input_release_button_2(void)
{
    input_handle_button_event(2, field_802C1018, 0, 0);
    controller_exit_current();
}

void input_release_button_3(void)
{
    input_handle_button_event(3, field_802C1018, 0, 0);
    controller_exit_current();
}

void input_release_button_4(void)
{
    input_handle_button_event(4, field_802C1018, 0, 0);
    controller_exit_current();
}

void input_release_button_5(void)
{
    input_handle_button_event(5, field_802C1018, 0, 0);
    controller_exit_current();
}

void input_second_release_button_0(void)
{
    input_handle_button_event(0, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void input_second_release_button_1(void)
{
    input_handle_button_event(1, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void input_second_release_button_2(void)
{
    input_handle_button_event(2, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void input_second_release_button_3(void)
{
    input_handle_button_event(3, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void input_second_release_button_4(void)
{
    input_handle_button_event(4, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void input_second_release_button_5(void)
{
    input_handle_button_event(5, field_802ECDA0, 1, 0);
    controller_exit_current();
}

void input_press_button_0(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(0, field_801AF3B0);
    input_handle_button_event(0, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void input_press_button_1(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(1, field_801AF3B0);
    input_handle_button_event(1, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void input_press_button_2(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(2, field_801AF3B0);
    input_handle_button_event(2, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void input_press_button_3(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(3, field_801AF3B0);
    input_handle_button_event(3, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void input_press_button_4(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(4, field_801AF3B0);
    input_handle_button_event(4, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void input_press_button_5(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(5, field_801AF3B0);
    input_handle_button_event(5, field_801AF3B0, 0, 1);
    controller_exit_current();
}

void input_second_press_button_0(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(0, field_802C0CF8);
    input_handle_button_event(0, field_802C0CF8, 1, 1);
    controller_exit_current();
}

void input_second_press_button_3(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(3, field_802C0CF8);
    input_handle_button_event(3, field_802C0CF8, 1, 1);
    controller_exit_current();
}

void input_press_button_6(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(6, field_802C0C20);
    input_handle_button_event(6, field_802C0C20, 0, 1);
}

void input_press_button_9(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(9, field_802C0C20);
    input_handle_button_event(9, field_802C0C20, 0, 1);
}

void input_press_button_7(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(7, field_802C0C20);
    input_handle_button_event(7, field_802C0C20, 0, 1);
}

void input_press_button_8(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(8, field_802C0C20);
    input_handle_button_event(8, field_802C0C20, 0, 1);
}

void input_second_press_button_6(void)
{
    if (--field_8009A9C4 < 0) field_8009A9C4 = 0;
    if ((u16)field_802ECE18 == 1) input_drop_press(6, field_800EEBC0);
    input_handle_button_event(6, field_800EEBC0, 1, 1);
}

void input_second_press_button_9(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(9, field_800EEBC0);
    input_handle_button_event(9, field_800EEBC0, 1, 1);
}

void input_second_press_button_7(void)
{
    if (++field_8009A9C4 >= 10) field_8009A9C4 = 9;
    if ((u16)field_802ECE18 == 1) input_drop_press(7, field_800EEBC0);
    input_handle_button_event(7, field_800EEBC0, 1, 1);
}

void input_second_press_button_8(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(8, field_800EEBC0);
    input_handle_button_event(8, field_800EEBC0, 1, 1);
}

void input_press_button_10(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(10, field_801AF3B0);
    input_handle_button_event(10, field_801AF3B0, 0, 1);
}

void input_press_button_11(void)
{
    if ((u16)field_802ECE18 == 1) input_drop_press(11, field_801AF3B0);
    field_8009A8EC++;
    input_handle_button_event(11, field_801AF3B0, 0, 1);
}
