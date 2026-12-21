#include "scene_geometry.h"

/* Truncate to a word before narrowing. No saturation to signed halfword. */
void transform_view_point(SceneVertex *in, SceneVertex *out)
{
    float x = in->x;
    float y = in->y;
    float z = in->z;
    float depth;
    out->x = (int)(field_801114F8[0][0] * x + field_801114F8[0][1] * y + field_801114F8[0][2] * z + field_8011151C);
    out->y = (int)(field_801114F8[1][0] * x + field_801114F8[1][1] * y + field_801114F8[1][2] * z + field_80111520);
    depth = field_801114F8[2][0] * x;
    depth += field_801114F8[2][1] * y;
    depth += field_801114F8[2][2] * z;
    depth += field_80111524;
    out->z = depth > 1.0f ? (int)depth : 1;
}
