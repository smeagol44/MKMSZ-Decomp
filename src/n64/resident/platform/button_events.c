/* Handlers for button press and release events. */
#include "action_calls.h"
#include "triples.h"
#include "scene_trigger.h"
#include "animation_frames.h"
#include "input_history.h"
#include "actors.h"

extern short scheduler_mode;
extern void input_drop_press(int, void *);
extern void controller_exit_current(void);
extern short game_mode;
extern u16 field_8009A8D2;
extern byte second_press_ring[];
extern int field_8009A94C;

void input_second_press_button_1(void)
{
    u16 *p = &field_8009A8D2;
    *p += 12;
    if ((u16)game_mode == 1) input_drop_press(1, second_press_ring);
    input_handle_button_event(1, second_press_ring, 1, 1);
    controller_exit_current();
}

void input_second_press_button_2(void)
{
    int *p = &field_8009A94C;
    *p += 8;
    if ((u16)game_mode == 1) input_drop_press(2, second_press_ring);
    input_handle_button_event(2, second_press_ring, 1, 1);
    controller_exit_current();
}

void input_second_press_button_4(void)
{
    u16 *p = &field_8009A8D2;
    *p -= 12;
    if ((u16)game_mode == 1) input_drop_press(4, second_press_ring);
    input_handle_button_event(4, second_press_ring, 1, 1);
    controller_exit_current();
}

void input_second_press_button_5(void)
{
    int *p = &field_8009A94C;
    *p -= 8;
    if ((u16)game_mode == 1) input_drop_press(5, second_press_ring);
    input_handle_button_event(5, second_press_ring, 1, 1);
    controller_exit_current();
}

void input_second_release_start(void)
{
    if (scheduler_mode == 2) {
        scheduler_mode = 0;
    }
    controller_exit_current();
}

void input_release_button_10(void)
{
    volatile int count;
    count += 1;
    controller_exit_current();
}

void input_release_button_11(void) {
    volatile int count;

    count = count + 1;
    controller_exit_current();
}

void input_run_release_stub(void) {}

void input_run_press_stub(void) {}

void input_event_6_press_stub(void) {}
