#include "actors.h"
#include "wind_facing.h"

extern int animation_advance(Actor *);
extern void wind_boss_hover(int, int, int);

void wind_boss_idle_hover(int count, int a, int b)
{
    Actor *actor = g_current_controller->actor;
    int i;

    for (i = 0; i < count; i++) {
        wind_boss_face_player(actor);
        animation_advance(actor);
        wind_boss_hover(a, b, 2);
    }
}
