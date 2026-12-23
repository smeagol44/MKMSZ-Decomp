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

    encounter_body_center.x = player_actor->x >> 8;
    encounter_body_center.y = player_actor->y >> 8;
    encounter_body_center.z = player_actor->z >> 8;
    encounter_body_box.x0 = left.x - encounter_body_center.x;
    encounter_body_box.y0 = left.y - encounter_body_center.y;
    encounter_body_box.z0 = 0;
    encounter_body_box.x1 = right.x - encounter_body_center.x;
    encounter_body_box.y1 = right.y - encounter_body_center.y;
    encounter_body_box.z1 = 0;

    left.y = actor_top_fixed(player_actor) >> 8;
    right.y = actor_bottom_fixed(player_actor) >> 8;
    left.x = actor_left_fixed(player_actor) >> 8;
    right.x = actor_right_fixed(player_actor) >> 8;
    ADJUST();

    encounter_blow_center.x = x;
    if (!(encounter_actor->render & 0x10))
        encounter_blow_center.x += (u32)region->x_when_unflipped;
    encounter_blow_center.y = y;
    encounter_blow_center.z = encounter_actor->z >> 8;
    low.p.x = encounter_blow_center.x + (u32)region->x0 * 2;
    low.p.y = encounter_blow_center.y + (u32)region->y0 * 2 + 0xD8;
    high.p.x = encounter_blow_center.x + (u32)region->x1 * 2;
    high.p.y = encounter_blow_center.y + (u32)region->y1 * 2 + 0xD8;
    encounter_blow_box.x0 = region->x0;
    encounter_blow_box.y0 = (u32)region->y0 + 0x6C;
    encounter_blow_box.z0 = 0;
    encounter_blow_box.x1 = region->x1;
    encounter_blow_box.y1 = (u32)region->y1 + 0x6C;
    encounter_blow_box.z1 = 0;
    if ((int)right.x < low.p.x || (int)right.y < low.p.y ||
        (int)left.x > high.p.x || (int)left.y > high.p.y)
        return 0x4000;
    return 0x8000;
}
