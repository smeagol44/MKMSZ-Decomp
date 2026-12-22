#include "actors.h"
#include "restart.h"
extern void action_begin(Actor *);
extern void fighter_show_in_front(void);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16);
extern Controller *controller_clone_alloc(int, Process);
extern void controller_wait(int);
extern int animation_advance(byte *);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void animation_rate_init(u16), animation_rate_advance(void);
extern void enemy_spear_process(void);
extern void enemy_select_band(void);

void enemy_throw_spear(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c;
    int d;
    action_begin(a);
    g_current_controller->action = 0x1D;
    fighter_show_in_front();
    animation_select_stream(1, 2);
    animation_play_phase(3);
    c = controller_clone_alloc(0x800, enemy_spear_process);
    c->field680 = 0;
    c->field684 = g_current_controller;
    do {
        controller_wait(1);
    } while (c->field680 == 0);
    if (c->field680 == 2) {
        animation_advance((byte *)a);
        controller_wait(6);
        player_set_horizontal_velocity((byte *)c->actor, (c->actor->render & 0x10) ? 0x60000 : -0x60000);
        animation_rate_init(3);
        do {
            animation_rate_advance();
            controller_wait(1);
            d = g_player_controller->actor->x - a->x;
            if (d < 0) d = a->x - g_player_controller->actor->x;
        } while ((d >> 8) > 0x3C);
    }
    c->action = 0;
    g_current_controller->action = 0;
    if (c->field680 == 2) RESUME(enemy_select_band);
}
