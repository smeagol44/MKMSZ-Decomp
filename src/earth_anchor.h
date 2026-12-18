#ifndef EARTH_ANCHOR_H
#define EARTH_ANCHOR_H
#include "actors.h"

typedef struct { byte pad[0x2C]; int x, y; byte pad34[0x10]; int frame; } Pose;

extern Pose *field_8010BCA0;
extern Actor *field_802C1900;

static __inline__ int anchor_delta(int direction)
{
    u32 dx = (u32)field_8010BCA0[14].x << 8;
    u32 x = field_802C1900->x;
    u32 px = player_actor->x;
    if (!(field_802C1900->render & 0x10)) {
        if (direction < 0)
            return px - (x - dx);
        return (x - dx) - px;
    }
    if (direction < 0)
        return px - (dx + x);
    return (dx + x) - px;
}

/* The sign test and the two distance paths each read pose 14.
 * Keep both facing branches and the second set of reads. */
#define ANCHOR_DISTANCE(result, tag) \
    { \
        u32 dx = (u32)field_8010BCA0[14].x << 8; \
        u32 x = field_802C1900->x; \
        u32 px = player_actor->x; \
        if (!(field_802C1900->render & 0x10)) { \
            if ((int)((x - dx) - px) < 0) \
                goto negative_##tag; \
            goto positive_##tag; \
        } \
        if ((int)((dx + x) - px) < 0) { \
negative_##tag: \
            result = anchor_delta(-1); \
        } else { \
positive_##tag: \
            result = anchor_delta(1); \
        } \
    }

#endif
