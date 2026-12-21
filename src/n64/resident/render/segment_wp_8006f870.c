#include "resource_calls.h"
#include "action_calls.h"
extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);
extern void scene_link_tables(byte *, byte *, Bounds **, void *, void *);
extern Actor *actor_alloc(void);
extern short g_stage_selector;
extern int field_8009A630;
extern byte *field_800C271C, *field_802E6E40;
extern Bounds *field_802ECD70;
extern byte field_802C1A00[], field_802E82A0[];
extern Actor *field_802C0DA0, *field_802C1900;
typedef struct { byte pad[0x88]; short sx, sy; } ActorScale;
void scene_load_auxiliary_model(void)
{
    byte *first;
    int saved;
    saved = field_8009A630;
    first = (byte *)arena_bump_alloc(file_unpacked_size(0x56));
    raw_file_load(0x56, first);
    field_800C271C = (byte *)arena_bump_alloc(file_unpacked_size(0x57));
    raw_file_load(0x57, field_800C271C);
    scene_link_tables(first, 0, &field_802ECD70, field_802C1A00, field_802E82A0);
    field_802C0DA0 = actor_alloc();
    actor_list_insert(field_802C0DA0, &active_actors);
    field_802C0DA0->render = 0x80;
    field_802C0DA0->flags = 0x40;
    field_802C0DA0->field8E = 1;
    field_802C0DA0->base = field_802E6E40;
    field_802C0DA0->bounds = field_802ECD70;
    ((ActorScale *)field_802C0DA0)->sx = 0x70;
    ((ActorScale *)field_802C0DA0)->sy = 0x70;
    field_802C0DA0->x = 0x8E8000;
    if (g_stage_selector != 9) field_802C0DA0->flags |= 0x20;
    field_802C0DA0->y = -0x2D00;
    if (g_stage_selector == 9)
        field_802C0DA0->z = 0;
    else
        field_802C0DA0->z = 0x37226;
    field_8009A630 = saved;
    field_802C0DA0->fieldAE = 0x400;
    field_802C1900 = field_802C0DA0;
}
