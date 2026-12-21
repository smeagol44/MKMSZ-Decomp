#include "encounter_boxes.h"
#include "contact_bounds.h"

extern int actor_bottom_fixed(Actor *a);
extern int actor_bottom_pixels(Actor *a);
extern int actor_left_pixels(Actor *a);
extern int actor_right_pixels(Actor *a);
extern int actor_top_fixed(Actor *a);
extern int actor_top_pixels(Actor *a);

/* The first pass publishes pixel-space offsets. The second replaces
 * the local bounds with the fixed-coordinate path for the actual test. */
#define ADJUST() \
    if ((g_player_controller->action != 0x210) & (g_player_controller->action != 0x215)) { \
        width = right.x - left.x; \
        if (width < 0) width = left.x - right.x; \
        contact_inset_horizontal(&left, &right, width, STRIKE_INSET_X); \
    }

int player_overlaps_encounter_region(EncounterRegion *region, int x, int y)
{
    ContactPointYX left, right;
    int width;
    Corner low, high;

    left.y = actor_top_pixels(player_actor);
    right.y = actor_bottom_pixels(player_actor);
    left.x = actor_left_pixels(player_actor);
    right.x = actor_right_pixels(player_actor);
    ADJUST();

    field_802E71E8.x = player_actor->x >> 8;
    field_802E71E8.y = player_actor->y >> 8;
    field_802E71E8.z = player_actor->z >> 8;
    field_802E7278.x0 = left.x - field_802E71E8.x;
    field_802E7278.y0 = left.y - field_802E71E8.y;
    field_802E7278.z0 = 0;
    field_802E7278.x1 = right.x - field_802E71E8.x;
    field_802E7278.y1 = right.y - field_802E71E8.y;
    field_802E7278.z1 = 0;

    left.y = actor_top_fixed(player_actor) >> 8;
    right.y = actor_bottom_fixed(player_actor) >> 8;
    left.x = actor_left_fixed(player_actor) >> 8;
    right.x = actor_right_fixed(player_actor) >> 8;
    ADJUST();

    field_802C1758.x = x;
    if (!(field_802C1900->render & 0x10))
        field_802C1758.x += (u32)region->x_when_unflipped;
    field_802C1758.y = y;
    field_802C1758.z = field_802C1900->z >> 8;
    low.p.x = field_802C1758.x + (u32)region->x0 * 2;
    low.p.y = field_802C1758.y + (u32)region->y0 * 2 + 0xD8;
    high.p.x = field_802C1758.x + (u32)region->x1 * 2;
    high.p.y = field_802C1758.y + (u32)region->y1 * 2 + 0xD8;
    field_80111DD0.x0 = region->x0;
    field_80111DD0.y0 = (u32)region->y0 + 0x6C;
    field_80111DD0.z0 = 0;
    field_80111DD0.x1 = region->x1;
    field_80111DD0.y1 = (u32)region->y1 + 0x6C;
    field_80111DD0.z1 = 0;
    if ((int)right.x < low.p.x || (int)right.y < low.p.y ||
        (int)left.x > high.p.x || (int)left.y > high.p.y)
        return 0x4000;
    return 0x8000;
}
