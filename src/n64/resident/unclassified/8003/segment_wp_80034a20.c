#include "actors.h"
extern int actor_top_pixels(Actor *a);
extern int actor_bottom_pixels(Actor *a);
#define TOP actor_top_pixels(g_current_controller->actor)
#define BOT actor_bottom_pixels(g_current_controller->actor)
int fighter_is_low(void)
{
    volatile int d = (TOP - BOT) < 0 ? (BOT - TOP) : (TOP - BOT);
    if (d < 0x50) return 0x8000;
    return 0x4000;
}
