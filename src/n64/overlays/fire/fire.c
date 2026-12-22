#include "fire.h"
extern u32 script_bits;
extern void animation_play_phase(u16), controller_wait(int), controller_exit_current(void);

void fire_script_0(void)
{
    fire_switch_request_0 = 1;
    script_bits |= 1u << g_current_controller->arg0;
    animation_play_phase(4);
    while (fire_switch_request_0 > 0) controller_wait(2);
    animation_play_phase(4);
    script_bits &= ~(1u << g_current_controller->arg0);
    controller_exit_current();
}

void fire_script_1(void)
{
    if (fire_switch_request_1 > 0 || fire_switch_request_2 > 0) controller_exit_current();
    fire_switch_request_1 = 1;
    script_bits |= 1u << g_current_controller->arg0;
    animation_play_phase(4);
    while (fire_switch_request_1 > 0 || fire_switch_request_2 > 0) controller_wait(2);
    animation_play_phase(4);
    script_bits &= ~(1u << g_current_controller->arg0);
    controller_exit_current();
}

void fire_script_2(void)
{
    if (fire_switch_request_1 > 0 || fire_switch_request_2 > 0) controller_exit_current();
    fire_switch_request_2 = 1;
    script_bits |= 1u << g_current_controller->arg0;
    animation_play_phase(4);
    while (fire_switch_request_2 > 0 || fire_switch_request_1 > 0) controller_wait(2);
    animation_play_phase(4);
    script_bits &= ~(1u << g_current_controller->arg0);
    controller_exit_current();
}
