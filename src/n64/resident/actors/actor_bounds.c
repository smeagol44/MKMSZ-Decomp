/* Actor edges against the view and against each other. */
#include "action_calls.h"
#include "paired_animation.h"
#include "view_vector.h"

extern int actor_top_pixels(Actor *a);
extern int actor_left_pixels(Actor *a);
extern int actor_right_pixels(Actor *a);
extern int view_scale;
extern int view_divisor;
extern struct { byte matrix[20]; Vec offset; } view_matrix;

void actor_top_discard(void)
{
    actor_top_pixels(g_current_controller->actor);
}

int actor_left_view(Actor *a, int margin)
{
    int xlimit = view_scale * 160 / view_divisor;
    int ylimit = view_scale * 120 / view_divisor;
    int xh, yh;
    Vec input, out;
    input.x = a->x >> 8;
    input.y = a->y >> 8;
    input.z = a->z >> 8;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    xh = xlimit / 2;
    yh = ylimit / 2;
    transform_rotate_words(view_matrix.matrix, &input, &out);
    if ((int)a->velocity_x < 0) {
        if (out.x < -xh - margin) return 1;
    } else if ((int)a->velocity_x > 0) {
        if (xh + margin < out.x) return 1;
    }
    if ((int)a->velocity_y < 0) {
        if (out.y < -yh - margin) return 1;
    } else if ((int)a->velocity_y > 0) {
        if (yh + margin < out.y) return 1;
    }
    return 0;
}

int point_outside_view(int x, int y, int z)
{
    int xlimit = view_scale * 160 / view_divisor;
    int ylimit = view_scale * 120 / view_divisor;
    Vec input, out;
    input.x = x;
    input.y = y;
    input.z = z;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    transform_rotate_words(view_matrix.matrix, &input, &out);
    xlimit += 48;
    ylimit += 48;
    if ((out.x < 0 ? -out.x : out.x) > xlimit) return 1;
    if ((out.y < 0 ? -out.y : out.y) > ylimit) return 1;
    return 0;
}

int actor_leading_edge(Actor *arg0)
{
    int var_v0;

    if (!(arg0->render & 0x10)) {
        var_v0 = actor_right_pixels(arg0) << 0x10;
    } else {
        var_v0 = actor_left_pixels(arg0) << 0x10;
    }
    return var_v0 >> 0x10;
}
