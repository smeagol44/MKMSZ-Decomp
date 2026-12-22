#include "resource_calls.h"
#include "action_calls.h"
#include "restart.h"

extern void *fill_bytes_signed_count(void *, int, int);
extern int random_uniform(int), func_800343E8(void);
extern Actor *fighter_create_from_selector(u16, u16, int, byte *, int);
extern void fighter_set_start_x(Actor *), animation_start_primary(short), func_80031C10(void);
extern void func_800039AC(void), fighter_wait_by_rope(void);
extern byte *field_800C25B4;
extern int field_802C0FF0, field_8009F748[];

extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);
extern void palette_free(short);
extern Controller *field_801AE548;
extern u16 field_800A5F54[];
extern int field_8009A644[];

void func_8002F00C(void)
{
    Actor *actor;
    u32 x = g_current_controller->args[6];
    u32 y = g_current_controller->args[7];
    int z = g_current_controller->arg0;
    byte *buffer = (byte *)arena_bump_alloc(file_unpacked_size(0x99));
    raw_file_load(0x99, buffer);
    fill_bytes_signed_count(&g_current_controller->input, 0, 0xA0);
    random_uniform(600);
    palette_free(0x84);
    palette_free(0x86);
    palette_upload(buffer + 0x35580, 256, 0x84, 0);
    actor = fighter_create_from_selector(8, 1, 0, buffer, 0);
    g_current_controller->actor = actor;
    g_current_controller->floor_y = y;
    g_current_controller->field654 = field_800A5F54[actor->field78];
    g_current_controller->field6BC = field_8009A644[g_current_controller->actor->field78];
    actor->fieldD8 = field_8009F748[actor->field78];
    actor->layer = field_802C0FF0;
    actor->texture_copy = 0x21;
    fighter_set_start_x(actor);
    animation_start_primary(0);
    actor_list_insert(actor, &active_actors);
    actor->palette = 4;
    actor->fieldDC = 0;
    actor->z = actor->field40 = z;
    actor->y = actor->field3C = y;
    actor->x = actor->field38 = x;
    actor->field14 = 0;
    actor->phase = 0;
    actor->render = 0x40;
    actor->flags |= 0x12;
    actor_clear_motion(actor);
    animation_rate_init(2);
    field_801AE548 = g_current_controller;
    g_current_controller->field6D0 = 1;
    if ((u16)func_800343E8() == 0x4000) func_80031C10();
    RESUME_WITH_TARGET(func_800039AC);
}

/* The clone sites pass process arguments through the same words later
 * used for actor and stream pointers. Capture them before clearing +638. */
void func_8002F264(void)
{
    byte *stream = g_current_controller->stream;
    Actor *actor;
    u32 texture, x, y;
    int z;
    u16 kind;
    controller_exit_current();
    texture = (u32)g_current_controller->actor;
    x = g_current_controller->args[6];
    y = g_current_controller->args[7];
    z = g_current_controller->arg0;
    fill_bytes_signed_count(&g_current_controller->input, 0, 0xA0);
    g_current_controller->field69C = (int)stream;
    g_current_controller->field6A0 = g_current_controller->records;
    random_uniform(600);
    actor = fighter_create_from_selector(12, 1, 0, field_800C25B4, 0);
    g_current_controller->actor = actor;
    g_current_controller->floor_y = y;
    g_current_controller->field654 = 0xA6;
    actor->fieldD8 = field_8009F748[actor->field78];
    actor->texture_copy = texture;
    actor->layer = field_802C0FF0;
    fighter_set_start_x(actor);
    animation_start_primary(0);
    actor_list_insert(actor, &active_actors);
    g_current_controller->field6BC = 0;
    if (g_current_controller->args[0] == 2) {
        actor->fieldDC = g_current_controller->records;
        actor->fieldE0 = g_current_controller->args[1];
        actor->fieldE4 = g_current_controller->args[1];
        g_current_controller->field6BC |= 1;
    } else {
        actor->fieldDC = 0;
    }
    /* The high-half store precedes the full position write in this build. */
    *(short *)&actor->y = -0x200;
    actor->z = actor->field40 = z;
    actor->y = actor->field3C = y;
    actor->x = actor->field38 = x;
    actor->field14 = 0;
    actor->phase = 0;
    actor->render = 0x40;
    actor->texture_copy = texture;
    actor->flags |= 0x12;
    actor_clear_motion(actor);
    animation_rate_init(2);
    if (actor->field78 == 7) {
        RESUME_WITH_TARGET(func_800039AC);
    }
    kind = actor->field78;
    if ((kind == 2) | (kind == 5)) actor->render |= 0x100;
    if ((u16)func_800343E8() == 0x4000) func_80031C10();
    if (g_current_controller->field69C & 0x8000) {
        RESUME_WITH_TARGET(fighter_wait_by_rope);
    }
    RESUME_WITH_TARGET(func_800039AC);
}

/* Word offsets are relative to the base in a3. The third argument slot
 * is unused here. Keep the fifth at the caller's stack offset 0x10. */
extern int palette_acquire(byte *, short, short);
extern int field_800B13D0[];
extern void fighter_place_on_floor(void);

Actor *fighter_create_from_selector(u16 kind, u16 variant, int unused, byte *base, int arg4)
{
    u16 flags = 0;
    u32 *record = (u32 *)(base + *(u32 *)base);
    Actor *actor;
    int palette;
    while (*record == 8)
        record = (u32 *)(base + record[2]);
    actor = actor_from_selector((u32 *)(base + *record), arg4, base, 0);
    palette = palette_acquire(base + field_800B13D0[kind] + 4, 256, 0);
    if (palette < 0) controller_exit_current();
    actor->palette = palette - 0x80;
    actor->field78 = kind;
    if ((u16)(kind - 11) < 2) actor->flags |= 0x2000;
    actor->render |= 0x40;
    if (kind != 12) flags |= variant << 4;
    actor->flags |= (u16)flags;
    fighter_place_on_floor();
    g_current_controller->field6BE = 0;
    return actor;
}
