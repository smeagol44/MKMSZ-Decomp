#include "path_spline.h"

#define X (actor->x >> 8)
#define P (actor->previous_x >> 8)
#define NEXT ((actor->x + ((int)actor->velocity_x >> 6)) >> 8)
#define ABS(x) ((x) < 0 ? -(x) : (x))

int path_try_attach_actor(Path *arg, Actor *actor, Controller *c, int id)
{
    /* The derivative slots used by 80027878 are untouched here. */
    int powers[4], unused1[4], coords[4], weights[4], unused2[4];
    volatile int scratch;
    int startX, startY, startZ, endX, endY, endZ;
    Path *path = arg;

    if (!path->active || (path->flags & 0x4000))
        return 0;
    if (field_8009F738 > 0) {
        field_8009F738--;
        return 0;
    }
    field_8009F738 = 0;
    if ((int)actor->path_id - 1 == id)
        return 1;

    path_load_catmull_rom_numerator_q13(field_800B8C80.flat);
    FILL(powers, 0, 0, 0, 0x2000);
    path_weight_columns_q13(powers, field_800B8C80.matrix, weights);
    HALVE(weights);
    POSITION(-1, start);

    path_load_catmull_rom_numerator_q13(field_800B8C80.flat);
    FILL(powers, 0x2000, 0x2000, 0x2000, 0x2000);
    path_weight_columns_q13(powers, field_800B8C80.matrix, weights);
    HALVE(weights);
    POSITION(path->count - 2, end);

    if ((NEXT > startX && NEXT < endX) ||
        (X >= startX && X <= endX) ||
        (P <= startX && X >= startX) ||
        (P >= endX && X <= endX) ||
        (P >= startX && X >= startX && X <= endX) ||
        (P <= endX && X >= startX && X <= endX)) {
        /* Both choices start the same search. Keep the comparison so
         * GCC retains the otherwise unused endpoint differences. */
        if (ABS(X - startX) < ABS(X - endX))
            path_refine_actor_parameter(arg, actor, c, id);
        else
            path_refine_actor_parameter(arg, actor, c, id);
        if ((int)actor->path_position < path->minimum)
            return 0;
        if ((actor->y >> 8) > endY + 64)
            return 0;
        /* This actor slot holds the one-based index during attachment. */
        actor->path_id = (struct Pickup *)(id + 1);
        return 1;
    }
    return 0;
}

extern int angle_from_inverted_y(int, int);

#define AXIS_AND_TANGENT(axis) \
    POINTS(index - 1, axis); \
    path_dot_q13(weights, coords, &axis); \
    path_dot_q13(slopes, coords, &d##axis)

int path_evaluate_motion(int id, int pos, int speed, u32 *out,
                  int *outX, volatile int *outY, int *outZ, Actor *actor, PathTangent *tangent)
{
    int powers[4], deriv[4], coords[4], weights[4], slopes[4];
    volatile int scratch;
    int x, dx, y, dy, z, dz;
    int result = 1;
    int index, t, square;
    Path *path = &field_802C0FA8[id];

    speed >>= 2;
    if (!path->active)
        return 0;
    if (pos < path->minimum) {
        actor->path_id = 0;
        return 0;
    }

    index = ((pos - 0x10000) >> 16) + 1;
    t = pos & 0xFFFF;
    t += (int)((u32)(speed >> 4) * path->scale[index]) >> 12;
    if (t > 0xFFFF) {
        if (++index >= path->count) {
            /* Keep the overshoot when leaving at the upper end. */
            index--;
            actor->path_id = 0;
            result = 0;
        } else {
            t = 0;
        }
    } else if (t < 0) {
        if (--index < 0) {
            index = 0;
            t = 0;
            result = 0;
            field_8009F738 = 2;
            actor->path_id = 0;
        } else {
            t += 0x10000;
        }
    }

    t >>= 3;
    path_load_catmull_rom_numerator_q13(field_800B8C80.flat);
    square = (int)((u32)t * t) >> 13;
    FILL(powers, (int)((u32)square * t) >> 13, square, t, 0x2000);
    path_weight_columns_q13(powers, field_800B8C80.matrix, weights);
    HALVE(weights);

    deriv[0] = 3u * square;
    deriv[1] = 2 * t;
    deriv[2] = 0x2000;
    deriv[3] = 0;
    path_weight_columns_q13(deriv, field_800B8C80.matrix, slopes);
    slopes[0] /= 2;
    slopes[1] /= 2;
    slopes[2] /= 2;
    slopes[3] /= 2;

    AXIS_AND_TANGENT(x);
    AXIS_AND_TANGENT(y);
    AXIS_AND_TANGENT(z);
    if (tangent) {
        tangent->x = dx;
        tangent->y = dy;
        tangent->z = dz;
    }
    actor->heading_x = dx;
    actor->yaw = angle_from_inverted_y(dz, dx) + 0x400;
    actor->heading_z = dz;

    x += path->x;
    y += path->y;
    z += path->z;
    *out = ((u32)index << 16) + ((u32)t << 3);
    *outX = (u32)x << 8;
    *outY = (u32)y << 8;
    *outZ = (u32)z << 8;

    if (path->flags & 0x8000)
        result += result > 0;
    return result;
}
