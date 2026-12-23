#include "actors.h"
extern int random_uniform(int);
extern int texture_acquire(short, short);
extern Controller *controller_clone_alloc(int, Process);
extern void effect_play_at_copied_position(void), effect_drop_debris(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern signed char sfx_pan_from_view(void);

void water_god_defeat_splash(void)
{
    u32 saved;
    int i;
    int tex = texture_acquire(0x24, 0x20);
    if (tex > 0) {
        saved = g_current_controller->args[4];
        g_current_controller->arg0 = g_current_controller->actor->x + ((random_uniform(0x1E) - 0xF) << 8);
        g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y - (random_uniform(0x60) << 8) - 0x4600);
        g_current_controller->args[0] = g_current_controller->actor->z;
        g_current_controller->args[1] = 0;
        g_current_controller->args[2] = 4;
        g_current_controller->args[3] = 1;
        g_current_controller->args[4] = tex;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
        g_current_controller->args[4] = saved;
        sfx_play_random_sound(0xF8, 2, 0, sfx_pan_from_view());
    }
    for (i = 0; i < 4;) {
        g_current_controller->arg0 = g_current_controller->actor->x + ((random_uniform(0x1E) - 0xF) << 8);
        g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y - (random_uniform(0x60) << 8) - 0x5A00);
        i++;
        g_current_controller->args[0] = g_current_controller->actor->z;
        g_current_controller->args[1] = (random_uniform(0x1000) - 0x800) << 8;
        g_current_controller->args[2] = (random_uniform(0x800) - 0x400) << 8;
        controller_clone_alloc(0x100, effect_drop_debris);
    }
}
