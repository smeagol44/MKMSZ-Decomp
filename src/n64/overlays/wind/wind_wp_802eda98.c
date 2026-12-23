#include "action_calls.h"
#include "restart.h"
extern byte input_map_empty[];
extern byte input_map_attached[];
extern void animation_start_primary(short);
extern void player_enter_crouch(void);
extern void pickup_action(void);
extern signed char D_800EED7A;
extern signed char D_802ECE28;
extern byte D_802C11B0;

void wind_player_hold_pole(void)
{
    Actor *a = g_current_controller->actor;
    int dir = D_802ECE28;

    actor_set_input_map(a, (int) input_map_empty);
    special_lock = 1;
    D_802C11B0 = 1;
    actor_clear_motion(a);
    if (D_802ECE28 > 0) {
        a->roll = 0x400;
        a->draw_offset_x = 0x32;
        a->render &= ~0x10;
    } else if (D_802ECE28 < 0) {
        a->roll = -0x400;
        a->draw_offset_x = -0x1E;
        a->render |= 0x10;
    }
    actor_set_input_map(a, (int) input_map_attached);
    animation_select_stream(0, 0x46);
    animation_start_primary(0x46);
    g_current_controller->action = 0x30F;
    controller_wait(4);
    animation_play_phase(4);
    animation_rate_init(4);
    while (D_800EED7A) {
        animation_rate_advance();
        controller_wait(2);
    }
    a->draw_offset_x = 0;
    a->roll = 0;
    if (dir > 0)
        a->x += 0xC400;
    else
        a->x -= 0xC400;
    player_enter_crouch();
    special_lock = 0;
    RESUME_WITH_TARGET(pickup_action);
}
