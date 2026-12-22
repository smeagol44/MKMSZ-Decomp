#include "actors.h"
extern void controller_wait(int ticks);
extern void actor_prioritize_current_draw(void);
extern u16 strike_test_contact(int a, u16 b);
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_play_phase(u16 ticks);
extern void action_begin(Actor *actor);
extern int *field_800AF340[];

int action_run_strike_window(u16 mode, u16 ticks, u16 action, short index, u16 count, u16 sel)
{
    Actor *actor = g_current_controller->actor;

    switch (mode) {
    case 2:
        action_begin(actor);
        if (index >= 0)
            animation_select_stream(0, index);
        break;
    case 3:
        action_begin(actor);
        animation_select_stream(1, index);
        break;
    case 1:
        action_begin(actor);
        actor_prioritize_current_draw();
        if (index >= 0)
            animation_select_stream(0, index);
        break;
    case 0:
        action_begin(actor);
        break;
    }
    g_current_controller->action = action;
    animation_play_phase(ticks);
    do {
        if (strike_test_contact(field_800AF340[actor->field78][sel], 0) == 0x8000)
            return 0x8000;
        controller_wait(1);
    } while (--count);
    return 0x4000;
}
