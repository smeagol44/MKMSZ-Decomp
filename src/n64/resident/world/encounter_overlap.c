#include "encounter_boxes.h"
#include "contact_bounds.h"

/* The 802E727A view starts at box +2. The other alias preserves the
 * second load of the actor pointer before the final facing test. */
extern short field_802E727A[];
extern Actor *encounter_actor_reload;

int strike_overlaps_encounter_region(short *rect, int x1, int x2, int y, int height)
{
    Corner low, high;
    Corner other_low, other_high;
    int tmp;

    encounter_blow_center.x = player_actor->x >> 8;
    encounter_blow_center.y = player_actor->y >> 8;
    encounter_blow_center.z = player_actor->z >> 8;

    encounter_blow_box.x0 = (player_actor->render & 0x10 ? -rect[0] : rect[0] - rect[2]) * 90 / 100;
    encounter_blow_box.y0 = rect[1] * 94 / 100;
    encounter_blow_box.z0 = 0;
    encounter_blow_box.x1 = encounter_blow_box.x0 + rect[2] * 90 / 100;
    encounter_blow_box.y1 = encounter_blow_box.y0 + rect[3] * 94 / 100;
    encounter_blow_box.z1 = 0;

    low.p.y = encounter_blow_center.y + (int)((u32)rect[1] << 1) * 94 / 100;
    if (player_actor->render & 0x10)
        low.p.x = encounter_blow_center.x - (int)((u32)rect[0] << 1) * 90 / 100;
    else {
        int dx = rect[0] - rect[2];
        dx *= 2;
        low.p.x = encounter_blow_center.x + dx * 90 / 100;
    }
    high.p.x = low.p.x + (int)((u32)rect[2] << 1) * 90 / 100;
    high.p.y = low.p.y + (int)((u32)rect[3] << 1) * 94 / 100;

    encounter_body_center.x = encounter_actor->x >> 8;
    encounter_body_center.y = encounter_actor->y >> 8;
    encounter_body_center.z = encounter_actor->z >> 8;
    other_low.p.x = !(encounter_actor->render & 0x10)
        ? encounter_body_center.x - (u32)x1 * 2 : encounter_body_center.x + (u32)x1 * 2;
    other_low.p.y = encounter_body_center.y + (u32)y * 2 - height + 216;
    {
        int x = encounter_body_center.x;
        other_high.p.x = !(encounter_actor->render & 0x10) ? x - (u32)x2 * 2 : x + (u32)x2 * 2;
    }
    other_high.p.y = encounter_body_center.y + 216;
    if (other_high.p.x < other_low.p.x) {
        tmp = other_low.p.x;
        other_low.p.x = other_high.p.x;
        other_high.p.x = tmp;
    }

    {
        short *out;
        register Actor *other __asm__("$4");
        register int offset __asm__("$2");

        if (!(encounter_actor->render & 0x10))
            offset = -(u32)x1;
        else
            offset = x1;
        other = encounter_actor_reload;
        encounter_body_box.x0 = offset;
        out = field_802E727A;
        *out = (u32)y - height + 108;
        encounter_body_box.z0 = 0;
        out += 3;
        if (!(other->render & 0x10))
            offset = -(u32)x2;
        else
            offset = x2;
        *out = offset;
        encounter_body_box.y1 = 108;
        encounter_body_box.z1 = 0;
    }

    if (other_high.p.x < low.p.x || other_high.p.y < low.p.y ||
        other_low.p.x > high.p.x || other_low.p.y > high.p.y)
        return 0x4000;
    return 0x8000;
}
