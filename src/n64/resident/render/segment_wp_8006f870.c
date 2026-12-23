#include "resource_calls.h"
#include "action_calls.h"
extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);
extern void scene_link_tables(byte *, byte *, Bounds **, void *, void *);
extern Actor *actor_alloc(void);
extern short g_stage_selector;
extern int scene_object_count;
extern byte *field_800C271C, *scene_tree;
extern Bounds *prison_bridge_boss_pose;
extern byte field_802C1A00[], field_802E82A0[];
extern Actor *scene_actors, *encounter_actor;
typedef struct { byte pad[0x88]; short sx, sy; } ActorScale;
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
