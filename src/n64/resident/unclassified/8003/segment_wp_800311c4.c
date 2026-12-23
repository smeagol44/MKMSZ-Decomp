#include "actors.h"
extern int actor_bottom_pixels(Actor *a);
extern short field_800EEC20;
void actor_align_bottom_to_floor_line(Actor *a)
{
    int floor_y;
    int d = actor_bottom_pixels(a);
    floor_y = field_800EEC20;
    *(u16 *)&a->y += floor_y - d;
}
