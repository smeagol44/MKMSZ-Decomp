#include "actors.h"
extern int random_spread(int limit);
extern void controller_exit_current(void);
extern void controller_swap(Controller *a, Controller *b);
extern void effect_create_actor(int, byte *, int, int, int, int);
extern byte field_800B12DC[];

void spawn_throw_dust_wide(void)
{
    int dir;
    int x;
    int i;
    dir = (player_actor->render & 0x10) ? 1 : -1;
    g_current_controller->actor = 0;
    effect_create_actor(3, field_800B12DC, player_actor->x + dir * 0x4600 + (random_spread(0xF) << 8), player_actor->y + (random_spread(0xF) << 8), 0, 0x30);
    g_current_controller->args[6] = (u32)g_current_controller->next;
    for (i = 0; i <= 0x7800; i += 0x3C00) {
        effect_create_actor(3, field_800B12DC, player_actor->x - i * dir + (random_spread(0xF) << 8), player_actor->y + (random_spread(0xF) << 8), 0, 0);
    }
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
    controller_exit_current();
}
