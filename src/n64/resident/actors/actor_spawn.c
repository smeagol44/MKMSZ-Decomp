#include "resource_calls.h"
#include "action_calls.h"
#include "restart.h"

extern void *fill_bytes_signed_count(void *, int, int);
extern int random_uniform(int), actor_faces_player(void);
extern Actor *fighter_create_from_selector(u16, u16, int, byte *, int);
extern void fighter_set_start_x(Actor *), animation_start_primary(short), fighter_turn_in_place(void);
extern void enemy_enter_with_cameras(void), fighter_wait_by_rope(void);
extern byte *field_800C25B4;
extern int front_layer, body_height_by_kind[];

extern u32 arena_bump_alloc(u32);
extern int raw_file_load(int, void *);
extern void palette_free(short);
extern Controller *boss_controller;
extern u16 health_by_kind[];
extern int traits_by_kind[];

void wind_god_spawn(void)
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
    g_current_controller->health = health_by_kind[actor->kind];
    g_current_controller->trait_flags = traits_by_kind[g_current_controller->actor->kind];
    actor->body_height = body_height_by_kind[actor->kind];
    actor->layer = front_layer;
    actor->texture_copy = 0x21;
    fighter_set_start_x(actor);
    animation_start_primary(0);
    actor_list_insert(actor, &active_actors);
    actor->palette = 4;
    actor->path_id = 0;
    actor->z = actor->previous_z = z;
    actor->y = actor->previous_y = y;
    actor->x = actor->previous_x = x;
    actor->velocity_x = 0;
    actor->velocity_y = 0;
    actor->render = 0x40;
    actor->flags |= 0x12;
    actor_clear_motion(actor);
    animation_rate_init(2);
    boss_controller = g_current_controller;
    g_current_controller->difficulty_bias = 1;
    if ((u16)actor_faces_player() == 0x4000) fighter_turn_in_place();
    RESUME_WITH_TARGET(enemy_enter_with_cameras);
}

/* The clone sites pass process arguments through the same words later
 * used for actor and stream pointers. Capture them before clearing +638. */
void fire_god_spawn(void)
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
    g_current_controller->field6A0 = g_current_controller->arg1;
    random_uniform(600);
    actor = fighter_create_from_selector(12, 1, 0, field_800C25B4, 0);
    g_current_controller->actor = actor;
    g_current_controller->floor_y = y;
    g_current_controller->health = 0xA6;
    actor->body_height = body_height_by_kind[actor->kind];
    actor->texture_copy = texture;
    actor->layer = front_layer;
    fighter_set_start_x(actor);
    animation_start_primary(0);
    actor_list_insert(actor, &active_actors);
    g_current_controller->trait_flags = 0;
    if (g_current_controller->args[0] == 2) {
        actor->path_id = g_current_controller->arg1;
        actor->path_position = g_current_controller->args[1];
        actor->previous_path_position = g_current_controller->args[1];
        g_current_controller->trait_flags |= 1;
    } else {
        actor->path_id = 0;
    }
    /* The high-half store precedes the full position write in this build. */
    *(short *)&actor->y = -0x200;
    actor->z = actor->previous_z = z;
    actor->y = actor->previous_y = y;
    actor->x = actor->previous_x = x;
    actor->velocity_x = 0;
    actor->velocity_y = 0;
    actor->render = 0x40;
    actor->texture_copy = texture;
    actor->flags |= 0x12;
    actor_clear_motion(actor);
    animation_rate_init(2);
    if (actor->kind == 7) {
        RESUME_WITH_TARGET(enemy_enter_with_cameras);
    }
    kind = actor->kind;
    if ((kind == 2) | (kind == 5)) actor->render |= 0x100;
    if ((u16)actor_faces_player() == 0x4000) fighter_turn_in_place();
    if (g_current_controller->field69C & 0x8000) {
        RESUME_WITH_TARGET(fighter_wait_by_rope);
    }
    RESUME_WITH_TARGET(enemy_enter_with_cameras);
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
    actor->kind = kind;
    if ((u16)(kind - 11) < 2) actor->flags |= 0x2000;
    actor->render |= 0x40;
    if (kind != 12) flags |= variant << 4;
    actor->flags |= (u16)flags;
    fighter_place_on_floor();
    g_current_controller->control_flags = 0;
    return actor;
}
