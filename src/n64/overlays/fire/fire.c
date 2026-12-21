#include "actors.h"
extern int fire_802F18FC, fire_802F1920, fire_802F1904;
extern u32 script_bits;
extern void animation_play_phase(u16), controller_wait(int), controller_exit_current(void);

void fire_script_0(void)
{
    fire_802F18FC = 1;
    script_bits |= 1u << g_current_controller->arg0;
    animation_play_phase(4);
    while (fire_802F18FC > 0) controller_wait(2);
    animation_play_phase(4);
    script_bits &= ~(1u << g_current_controller->arg0);
    controller_exit_current();
}

void fire_script_1(void)
{
    if (fire_802F1920 > 0 || fire_802F1904 > 0) controller_exit_current();
    fire_802F1920 = 1;
    script_bits |= 1u << g_current_controller->arg0;
    animation_play_phase(4);
    while (fire_802F1920 > 0 || fire_802F1904 > 0) controller_wait(2);
    animation_play_phase(4);
    script_bits &= ~(1u << g_current_controller->arg0);
    controller_exit_current();
}

void fire_script_2(void)
{
    if (fire_802F1920 > 0 || fire_802F1904 > 0) controller_exit_current();
    fire_802F1904 = 1;
    script_bits |= 1u << g_current_controller->arg0;
    animation_play_phase(4);
    while (fire_802F1904 > 0 || fire_802F1920 > 0) controller_wait(2);
    animation_play_phase(4);
    script_bits &= ~(1u << g_current_controller->arg0);
    controller_exit_current();
}
