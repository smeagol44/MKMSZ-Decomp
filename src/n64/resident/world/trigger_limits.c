#include "trigger_switch.h"

extern int D_802C0D58;
extern Trigger *scene_blocks;
extern signed char scene_block_active[];

int trigger_test_actor_y(Actor *actor, Trigger *box)
{
    int y = actor->y >> 8;
    if (box->y >= y)
        return y >= (int)((u32)box->y - box->height);
    return 0;
}

/* Physically distinct from the identical test at 80034C00. */
int trigger_test_y_unsigned(int y, Trigger *box)
{
    y >>= 8;
    if (box->y >= y)
        return y >= (int)((u32)box->y - box->height);
    return 0;
}

int trigger_test_wall_boxes(Actor *actor, int margin)
{
    int x = actor->x >> 8;
    int y = actor->y >> 8;
    int i;

    for (i = 0; i < D_802C0D58; i++) {
        Trigger *box = &scene_blocks[i];
        int half;
        if (!scene_block_active[i])
            continue;
        if (box->y < y)
            continue;
        if (y < (int)((u32)box->y - box->height))
            continue;
        half = box->width >> 1;
        if (x < (int)((u32)box->x - half - margin))
            continue;
        if ((int)((u32)box->x + half + margin) < x)
            continue;
        return 1;
    }
    return 0;
}

int clamp_add(int x, int step, int limit)
{
    x = (u32)x + step;
    if (limit < x)
        x = limit;
    return x;
}

int clamp_subtract(int x, int step, int limit)
{
    x = (u32)x - step;
    if (x < limit)
        x = limit;
    return x;
}
