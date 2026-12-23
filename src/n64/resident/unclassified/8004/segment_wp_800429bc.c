#include "actors.h"
extern void action_begin(Actor *);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16);
extern void controller_wait(int);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_sound(int, int, int, signed char), sfx_play_random_kind_sound(int, int, int, int, int);
extern int strike_query(int, int);
typedef struct {
    byte pad[0x4C];
    int strike19;
    int strike20;
} View;
extern View *strike_lists_by_kind[];

void assassin_3_double_strike(void)
{
    int state = 0x4000, i;
    action_begin(g_current_controller->actor);
    sfx_play_random_sound(0x17f, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 6);
    animation_play_phase(4);
    for (i = 0; i < 5; i++) {
        if (state == 0x4000)
            state = (u16)strike_query(
                strike_lists_by_kind[g_current_controller->actor->kind]->strike19, 0);
        controller_wait(1);
    }
    sfx_play_random_sound(0x17f, 3, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_play_phase(4);
    state = 0x4000;
    for (i = 0; i < 5; i++) {
        if (state == 0x4000)
            state = (u16)strike_query(
                strike_lists_by_kind[g_current_controller->actor->kind]->strike20, 0);
        controller_wait(1);
    }
    controller_wait(30);
    animation_play_phase(4);
}
