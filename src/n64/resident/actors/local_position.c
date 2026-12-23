#include "action_calls.h"
#include "stage_path.h"
#include "matrix_ops.h"

extern Transform local_motion_transform;
extern void transform_install_rotation(void *), transform_install_translation(void *);

void actor_apply_local_displacement(byte *base, int dx, int dy)
{
    Actor *actor = (Actor *)base;
    short local[4];
    int world[4], unused[4];

    if (actor->render & 0x10)
        dx = 0u - dx;
    actor->heading_z = 0;
    actor->heading_x = 0;
    actor->yaw = -actor->yaw;
    transform_rotation_yxz((short *)(base + 0xAC), &local_motion_transform);
    actor->yaw = -actor->yaw;
    local_motion_transform.x = local_motion_transform.y = local_motion_transform.z = 0;
    transform_install_rotation(&local_motion_transform);
    transform_install_translation(&local_motion_transform);

    /* In this branch +0xDC supplies a path number, +0xE1 its segment. */
    if (actor->path_id) {
        Path *table = stage_motion_path;
        u32 offset = (u32)actor->path_id * sizeof(Path);
        register u32 step __asm__("$5");
        int scale;
        offset += (u32)table;
        offset += PATH_SEGMENT(actor) * sizeof(int);
        scale = *(int *)(offset - PATH_SCALE_BIAS);
        step = (u32)dx << 4;
        /* Keep the low product word before the logical right shift. */
        step = (long long)(int)step * scale;
        actor->y += (u32)dy << 8;
        actor->path_position += step >> 8;
    } else {
        local[0] = dx;
        local[1] = dy;
        local[2] = 0;
        transform_current_point(local, world, unused);
        world[0] = (u32)world[0] << 8;
        world[1] = (u32)world[1] << 8;
        world[2] = (u32)world[2] << 8;
        actor->x += (u32)world[0];
        actor->y += (u32)world[1];
        actor->z += (u32)world[2];
    }
}
