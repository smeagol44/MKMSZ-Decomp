#include "actors.h"
extern int texture_acquire(short, short);
extern Controller *controller_clone_alloc(int, Process);
extern void effect_play_at_copied_position(void);
#define G g_current_controller
void enemy_rising_strike_splash(void)
{
    u32 saved = G->args[4];
    int id;
    id = texture_acquire(0x40, 0x46);
    if (id > 0) {
        G->arg0 = G->actor->x;
        G->arg1 = (void *)(G->actor->y - 0x5000);
        G->args[0] = G->actor->z;
        G->args[1] = 16;
        G->args[2] = 6;
        G->args[3] = 1;
        G->args[4] = id;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
        G->args[1] = 0;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
    }
    id = texture_acquire(0x44, 0x40);
    if (id > 0) {
        G->arg0 = G->actor->x;
        G->arg1 = (void *)(G->actor->y - 0x9600);
        G->args[0] = G->actor->z;
        G->args[1] = 16;
        G->args[2] = 5;
        G->args[3] = 1;
        G->args[4] = id;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
    }
    id = texture_acquire(0x40, 0x40);
    if (id > 0) {
        saved = G->args[4];
        G->arg0 = G->actor->x;
        G->arg1 = (void *)(G->actor->y - 0x8200);
        G->args[0] = G->actor->z;
        G->args[1] = 16;
        G->args[2] = 2;
        G->args[3] = 1;
        G->args[4] = id;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
        G->args[1] = 0;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
    }
    G->args[4] = saved;
}
