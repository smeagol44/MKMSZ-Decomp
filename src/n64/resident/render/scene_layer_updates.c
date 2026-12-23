/* Per-frame updates of scene layers. */
#include "resource_calls.h"
#include "action_calls.h"
#include "actors.h"
#include "scene_geometry.h"

extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);
extern void scene_link_tables(byte *, byte *, Bounds **, void *, void *);
extern Actor *actor_alloc(void);
extern short g_stage_selector;
extern int scene_object_count;
extern byte *field_800C271C;
extern byte *scene_tree;
extern Bounds *prison_bridge_boss_pose;
extern byte field_802C1A00[];
extern byte field_802E82A0[];
extern Actor *scene_actors;
extern Actor *encounter_actor;
typedef struct { byte pad[0x88]; short sx, sy; } ActorScale;
extern volatile int stage_id;
extern byte *volatile field_80111EA8;
extern byte *field_801AF418;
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

void scene_publish_layer_offsets(void)
{
    register int s __asm__("$4") = stage_id;
    field_801AF418 = field_80111EA8;
}

void scene_load_auxiliary_model(void)
{
    byte *first;
    int saved;
    saved = scene_object_count;
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x56));
    raw_file_load(0x56, first);
    field_800C271C = (byte *)arena_bump_alloc(file_unpacked_size(0x57));
    raw_file_load(0x57, field_800C271C);
    scene_link_tables(first, 0, &prison_bridge_boss_pose, field_802C1A00, field_802E82A0);
    scene_actors = actor_alloc();
    actor_list_insert(scene_actors, &active_actors);
    scene_actors->render = 0x80;
    scene_actors->flags = 0x40;
    scene_actors->leaf_model = 1;
    scene_actors->base = scene_tree;
    scene_actors->bounds = prison_bridge_boss_pose;
    ((ActorScale *)scene_actors)->sx = 0x70;
    ((ActorScale *)scene_actors)->sy = 0x70;
    scene_actors->x = 0x8E8000;
    if (g_stage_selector != 9) scene_actors->flags |= 0x20;
    scene_actors->y = -0x2D00;
    if (g_stage_selector == 9)
        scene_actors->z = 0;
    else
        scene_actors->z = 0x37226;
    scene_object_count = saved;
    scene_actors->yaw = 0x400;
    encounter_actor = scene_actors;
}
