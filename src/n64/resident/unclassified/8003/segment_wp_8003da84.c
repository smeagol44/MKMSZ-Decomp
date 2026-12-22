#include "actors.h"
Controller *controller_clone_alloc(int type, Process entry);
void controller_wait(int ticks);
byte *animation_select_stream(u16 bank, short index);
void animation_step_secondary_at_word(u16 words, short index);
void animation_play_phase(u16 ticks);
extern void animation_skip_phase(void);
extern void enemy_rising_strike_process(void);

void enemy_launch_rising_strikes(void)
{
    animation_select_stream(1, 6);
    animation_play_phase(5);
    g_current_controller->arg0 = (int)g_current_controller;
    g_current_controller->records = 0;
    controller_clone_alloc(0x800, enemy_rising_strike_process);
    animation_select_stream(1, 6);
    animation_skip_phase();
    animation_play_phase(4);
    animation_step_secondary_at_word(8, 6);
    controller_wait(0x1E);
    if ((int)g_current_controller->records == 1) {
        g_current_controller->arg0 = (int)g_current_controller;
        g_current_controller->records = 0;
        controller_clone_alloc(0x800, enemy_rising_strike_process);
        controller_wait(0x28);
        if ((int)g_current_controller->records == 1) {
            g_current_controller->arg0 = (int)g_current_controller;
            controller_clone_alloc(0x800, enemy_rising_strike_process);
            controller_wait(0x3C);
        }
    } else {
        controller_wait(0xF);
    }
}
