#ifndef EARTH_ANCHOR_H
#define EARTH_ANCHOR_H
#include "encounter_pose.h"
#include "actors.h"

extern Actor *encounter_actor;

static __inline__ int anchor_delta(int direction)
{
    u32 dx = (u32)earth_boss_pose[14].x << 8;
    u32 x = encounter_actor->x;
    u32 px = player_actor->x;
    if (!(encounter_actor->render & 0x10)) {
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
        u32 dx = (u32)earth_boss_pose[14].x << 8; \
        u32 x = encounter_actor->x; \
        u32 px = player_actor->x; \
        if (!(encounter_actor->render & 0x10)) { \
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
