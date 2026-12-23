#include "scene_geometry.h"

/* Truncate to a word before narrowing. No saturation to signed halfword. */
void transform_view_point(SceneVertex *in, SceneVertex *out)
{
    float x = in->x;
    float y = in->y;
    float z = in->z;
    float depth;
    out->x = (int)(installed_rotation[0][0] * x + installed_rotation[0][1] * y + installed_rotation[0][2] * z + installed_translation_x);
    out->y = (int)(installed_rotation[1][0] * x + installed_rotation[1][1] * y + installed_rotation[1][2] * z + installed_translation_y);
    depth = installed_rotation[2][0] * x;
    depth += installed_rotation[2][1] * y;
    depth += installed_rotation[2][2] * z;
    depth += installed_translation_z;
    out->z = depth > 1.0f ? (int)depth : 1;
}
