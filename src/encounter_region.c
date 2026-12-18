#include "encounter_boxes.h"

extern int actor_bottom_fixed(Actor *a);
extern int actor_bottom_pixels(Actor *a);
extern int actor_left_pixels(Actor *a);
extern int actor_right_pixels(Actor *a);
extern int actor_top_fixed(Actor *a);
extern int actor_top_pixels(Actor *a);
typedef struct { u32 field0, field4; } PairView;
extern void func_8002E2C0(PairView *, PairView *, short, u32);

#define ADJUST() \
    if ((g_player_controller->action != 0x210) & (g_player_controller->action != 0x215)) { \
        width = b.field4 - a.field4; \
        if (width < 0) width = a.field4 - b.field4; \
        func_8002E2C0(&a, &b, width, 1); \
    }

int func_80066F94(int *region, int x, int y)
{
    PairView a, b;
    int width;
    Corner low, high;

    a.field0 = actor_top_pixels(player_actor);
    b.field0 = actor_bottom_pixels(player_actor);
    a.field4 = actor_left_pixels(player_actor);
    b.field4 = actor_right_pixels(player_actor);
    ADJUST();

    field_802E71E8.x = player_actor->x >> 8;
    field_802E71E8.y = player_actor->y >> 8;
    field_802E71E8.z = player_actor->z >> 8;
    field_802E7278.x0 = a.field4 - field_802E71E8.x;
    field_802E7278.y0 = a.field0 - field_802E71E8.y;
    field_802E7278.z0 = 0;
    field_802E7278.x1 = b.field4 - field_802E71E8.x;
    field_802E7278.y1 = b.field0 - field_802E71E8.y;
    field_802E7278.z1 = 0;

    a.field0 = actor_top_fixed(player_actor) >> 8;
    b.field0 = actor_bottom_fixed(player_actor) >> 8;
    a.field4 = actor_left_fixed(player_actor) >> 8;
    b.field4 = actor_right_fixed(player_actor) >> 8;
    ADJUST();

    field_802C1758.x = x;
    if (!(field_802C1900->render & 0x10))
        field_802C1758.x += (u32)region[5];
    field_802C1758.y = y;
    field_802C1758.z = field_802C1900->z >> 8;
    low.p.x = field_802C1758.x + (u32)region[1] * 2;
    low.p.y = field_802C1758.y + (u32)region[2] * 2 + 0xD8;
    high.p.x = field_802C1758.x + (u32)region[3] * 2;
    high.p.y = field_802C1758.y + (u32)region[4] * 2 + 0xD8;
    field_80111DD0.x0 = region[1];
    field_80111DD0.y0 = (u32)region[2] + 0x6C;
    field_80111DD0.z0 = 0;
    field_80111DD0.x1 = region[3];
    field_80111DD0.y1 = (u32)region[4] + 0x6C;
    field_80111DD0.z1 = 0;
    if ((int)b.field4 < low.p.x || (int)b.field0 < low.p.y ||
        (int)a.field4 > high.p.x || (int)a.field0 > high.p.y)
        return 0x4000;
    return 0x8000;
}
