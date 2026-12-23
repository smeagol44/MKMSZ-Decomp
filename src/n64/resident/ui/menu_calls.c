#include "input_history.h"

extern void input_drop_press(int, void *);
extern void controller_exit_current(void);
extern short game_mode;
extern int field_8009A9C4;
extern u32 field_8009A8EC;
extern byte field_802C1018[], field_802ECDA0[], player_press_ring[];
extern byte second_press_ring[], player_direction_ring[], second_direction_ring[];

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
    if ((u16)game_mode == 1) input_drop_press(0, player_press_ring);
    input_handle_button_event(0, player_press_ring, 0, 1);
    controller_exit_current();
}

void input_press_button_1(void)
{
    if ((u16)game_mode == 1) input_drop_press(1, player_press_ring);
    input_handle_button_event(1, player_press_ring, 0, 1);
    controller_exit_current();
}

void input_press_button_2(void)
{
    if ((u16)game_mode == 1) input_drop_press(2, player_press_ring);
    input_handle_button_event(2, player_press_ring, 0, 1);
    controller_exit_current();
}

void input_press_button_3(void)
{
    if ((u16)game_mode == 1) input_drop_press(3, player_press_ring);
    input_handle_button_event(3, player_press_ring, 0, 1);
    controller_exit_current();
}

void input_press_button_4(void)
{
    if ((u16)game_mode == 1) input_drop_press(4, player_press_ring);
    input_handle_button_event(4, player_press_ring, 0, 1);
    controller_exit_current();
}

void input_press_button_5(void)
{
    if ((u16)game_mode == 1) input_drop_press(5, player_press_ring);
    input_handle_button_event(5, player_press_ring, 0, 1);
    controller_exit_current();
}

void input_second_press_button_0(void)
{
    if ((u16)game_mode == 1) input_drop_press(0, second_press_ring);
    input_handle_button_event(0, second_press_ring, 1, 1);
    controller_exit_current();
}

void input_second_press_button_3(void)
{
    if ((u16)game_mode == 1) input_drop_press(3, second_press_ring);
    input_handle_button_event(3, second_press_ring, 1, 1);
    controller_exit_current();
}

void input_press_button_6(void)
{
    if ((u16)game_mode == 1) input_drop_press(6, player_direction_ring);
    input_handle_button_event(6, player_direction_ring, 0, 1);
}

void input_press_button_9(void)
{
    if ((u16)game_mode == 1) input_drop_press(9, player_direction_ring);
    input_handle_button_event(9, player_direction_ring, 0, 1);
}

void input_press_button_7(void)
{
    if ((u16)game_mode == 1) input_drop_press(7, player_direction_ring);
    input_handle_button_event(7, player_direction_ring, 0, 1);
}

void input_press_button_8(void)
{
    if ((u16)game_mode == 1) input_drop_press(8, player_direction_ring);
    input_handle_button_event(8, player_direction_ring, 0, 1);
}

void input_second_press_button_6(void)
{
    if (--field_8009A9C4 < 0) field_8009A9C4 = 0;
    if ((u16)game_mode == 1) input_drop_press(6, second_direction_ring);
    input_handle_button_event(6, second_direction_ring, 1, 1);
}

void input_second_press_button_9(void)
{
    if ((u16)game_mode == 1) input_drop_press(9, second_direction_ring);
    input_handle_button_event(9, second_direction_ring, 1, 1);
}

void input_second_press_button_7(void)
{
    if (++field_8009A9C4 >= 10) field_8009A9C4 = 9;
    if ((u16)game_mode == 1) input_drop_press(7, second_direction_ring);
    input_handle_button_event(7, second_direction_ring, 1, 1);
}

void input_second_press_button_8(void)
{
    if ((u16)game_mode == 1) input_drop_press(8, second_direction_ring);
    input_handle_button_event(8, second_direction_ring, 1, 1);
}

void input_press_button_10(void)
{
    if ((u16)game_mode == 1) input_drop_press(10, player_press_ring);
    input_handle_button_event(10, player_press_ring, 0, 1);
}

void input_press_button_11(void)
{
    if ((u16)game_mode == 1) input_drop_press(11, player_press_ring);
    field_8009A8EC++;
    input_handle_button_event(11, player_press_ring, 0, 1);
}
