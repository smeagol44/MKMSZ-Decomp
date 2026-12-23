#include "action_calls.h"

typedef struct {
    byte pad[0x40];
    int strike16;
} ActionView40;
extern ActionView40 *strike_lists_by_kind[];
extern short separation_pause;
extern void player_set_horizontal_velocity(byte *, u32);
extern int strike_query(int, int);
extern void player_afterimages(void);
extern void special_slide_recover(Actor *);

void special_super_slide(void)
{
    Actor *a;
    int i;

    a = g_current_controller->actor;
    g_current_controller->action = 0x215;
    action_begin(a);
    g_player_controller->mana -= 0x60;
    if (g_current_controller->actor->render & 0x10)
        player_set_horizontal_velocity((byte *)g_current_controller->actor, -0xACCCC);
    else
        player_set_horizontal_velocity((byte *)g_current_controller->actor, 0xACCCC);
    i = 0;
    animation_select_stream(1, 2);
    animation_rate_init(2);
    gameplay_sfx_wrapper(0x4E, 0, sfx_pan_from_view());
    separation_pause = 0x28;
    g_current_controller->args[6] = 0x22;
    do {
        controller_wait(1);
        animation_rate_advance();
        if (i == 4) {
            g_current_controller->arg0 = 30;
            controller_clone_alloc(0x123, player_afterimages);
        }
        if (g_current_controller->args[6] < 33)
            strike_query(strike_lists_by_kind[a->kind]->strike16, 0);
        i++;
    } while (--g_current_controller->args[6] && a->velocity_x);
    special_slide_recover(a);
}
