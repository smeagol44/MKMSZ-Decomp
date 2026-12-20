#include "scene_geometry.h"
u32 arena_bump_alloc(u32 size);
u32 arena_top_reallocate(u32 payload, u32 size);

SceneVertex *scene_index_face_vertices(RawFace *faces, int face_count, int *out_count)
{
    SceneVertex *out;
    SceneVertex *candidate;
    RawCorner *corner;
    int count, vertex, slot, face;

    out = (SceneVertex *)arena_bump_alloc(face_count * sizeof(SceneVertex) * 4);
    count = 0;
    for (face = 0; face < face_count; face++) {
        for (slot = 0; slot < 4; slot++) {
            corner = &faces[face].corners[slot];
            /* The first occurrence assigns the index used by every later face. */
            for (vertex = 0; vertex < count; vertex++) {
                candidate = &out[vertex];
                if (corner->x == candidate->x && corner->y == candidate->y && corner->z == candidate->z) {
                    corner->x = vertex;
                    break;
                }
            }
            if (vertex == count) {
                out[count].x = corner->x;
                out[count].y = corner->y;
                out[count].z = corner->z;
                corner->x = count;
                count++;
            }
        }
        /* Store S/T in units of 1/32 in the two remaining halfwords. */
        faces[face].corners[0].y = (faces[face].corners[2].value & 0xFF) << 5;
        faces[face].corners[0].z = ((faces[face].corners[2].value >> 8) & 0xFF) << 5;
        faces[face].corners[1].y = (faces[face].corners[3].value & 0xFF) << 5;
        faces[face].corners[1].z = ((faces[face].corners[3].value >> 8) & 0xFF) << 5;
        faces[face].corners[2].y = (faces[face].uv2 & 0xFF) << 5;
        faces[face].corners[2].z = ((faces[face].uv2 >> 8) & 0xFF) << 5;
        faces[face].corners[3].y = (faces[face].uv3 & 0xFF) << 5;
        faces[face].corners[3].z = ((faces[face].uv3 >> 8) & 0xFF) << 5;
    }
    arena_top_reallocate((u32)out, count * sizeof(SceneVertex));
    *out_count = count;
    return out;
}
