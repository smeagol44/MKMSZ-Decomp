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

    field_802C1758.x = player_actor->x >> 8;
    field_802C1758.y = player_actor->y >> 8;
    field_802C1758.z = player_actor->z >> 8;

    field_80111DD0.x0 = (player_actor->render & 0x10 ? -rect[0] : rect[0] - rect[2]) * 90 / 100;
    field_80111DD0.y0 = rect[1] * 94 / 100;
    field_80111DD0.z0 = 0;
    field_80111DD0.x1 = field_80111DD0.x0 + rect[2] * 90 / 100;
    field_80111DD0.y1 = field_80111DD0.y0 + rect[3] * 94 / 100;
    field_80111DD0.z1 = 0;

    low.p.y = field_802C1758.y + (int)((u32)rect[1] << 1) * 94 / 100;
    if (player_actor->render & 0x10)
        low.p.x = field_802C1758.x - (int)((u32)rect[0] << 1) * 90 / 100;
    else {
        int dx = rect[0] - rect[2];
        dx *= 2;
        low.p.x = field_802C1758.x + dx * 90 / 100;
    }
    high.p.x = low.p.x + (int)((u32)rect[2] << 1) * 90 / 100;
    high.p.y = low.p.y + (int)((u32)rect[3] << 1) * 94 / 100;

    field_802E71E8.x = field_802C1900->x >> 8;
    field_802E71E8.y = field_802C1900->y >> 8;
    field_802E71E8.z = field_802C1900->z >> 8;
    other_low.p.x = !(field_802C1900->render & 0x10)
        ? field_802E71E8.x - (u32)x1 * 2 : field_802E71E8.x + (u32)x1 * 2;
    other_low.p.y = field_802E71E8.y + (u32)y * 2 - height + 216;
    {
        int x = field_802E71E8.x;
        other_high.p.x = !(field_802C1900->render & 0x10) ? x - (u32)x2 * 2 : x + (u32)x2 * 2;
    }
    other_high.p.y = field_802E71E8.y + 216;
    if (other_high.p.x < other_low.p.x) {
        tmp = other_low.p.x;
        other_low.p.x = other_high.p.x;
        other_high.p.x = tmp;
    }

    {
        short *out;
        register Actor *other __asm__("$4");
        register int offset __asm__("$2");

        if (!(field_802C1900->render & 0x10))
            offset = -(u32)x1;
        else
            offset = x1;
        other = encounter_actor_reload;
        field_802E7278.x0 = offset;
        out = field_802E727A;
        *out = (u32)y - height + 108;
        field_802E7278.z0 = 0;
        out += 3;
        if (!(other->render & 0x10))
            offset = -(u32)x2;
        else
            offset = x2;
        *out = offset;
        field_802E7278.y1 = 108;
        field_802E7278.z1 = 0;
    }

    if (other_high.p.x < low.p.x || other_high.p.y < low.p.y ||
        other_low.p.x > high.p.x || other_low.p.y > high.p.y)
        return 0x4000;
    return 0x8000;
}
