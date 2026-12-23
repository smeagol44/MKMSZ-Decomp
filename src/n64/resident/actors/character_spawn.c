#include "action_calls.h"
#include "restart.h"

extern void *fill_bytes_signed_count(void *, int, int);
extern Actor *fighter_create_from_selector(u16, u16, int, byte *, int);
extern void fighter_set_start_x(Actor *), animation_start_primary(short);
extern void enemy_enter_with_cameras(void), fighter_wait_by_rope(void);
extern int field_802C0FF0, field_8009F748[];
extern Controller *field_801AE548;
extern u16 field_800A5F54[];
/* Character spawn process. The selector in args[0] indexes a table of
 * package bases. Halfwords at +6FA and +702 are the low halves of the
 * records and args[1] slots, read as observed. */
extern byte **field_800B14C0[];
extern struct Pickup *field_800B9BDC;
extern Actor *field_802C1BB8[];
extern Controller *field_801114A8[], *field_802ECD90;
extern Actor *actor_802E83DC;

void enemy_spawn(void)
{
    byte *stream;
    u32 texture, x, y;
    int z;
    short kind;
    u16 tag, mode;
    Actor *actor;
    u16 type;
    stream = g_current_controller->stream;
    if ((u16)(g_current_controller->type - 0x71) < 4) g_current_controller->type -= 0x6F;
    texture = (u32)g_current_controller->actor;
    x = g_current_controller->args[6];
    y = g_current_controller->args[7];
    z = g_current_controller->arg0;
    kind = g_current_controller->args[0];
    tag = ((u16 *)&g_current_controller->args[1])[1];
    mode = ((u16 *)&g_current_controller->arg1)[1];
    fill_bytes_signed_count(&g_current_controller->input, 0, 0xA0);
    g_current_controller->field69C = (int)stream;
    g_current_controller->field6A0 = field_800B9BDC;
    g_current_controller->difficulty_bias = g_current_controller->args[2];
    actor = fighter_create_from_selector(kind, 1, 0, *field_800B14C0[kind], 0);
    field_802C1BB8[g_current_controller->type] = actor;
    field_801114A8[g_current_controller->type] = g_current_controller;
    g_current_controller->actor = actor;
    g_current_controller->floor_y = y;
    g_current_controller->health = field_800A5F54[actor->kind];
    g_current_controller->opponent_actor = player_actor;
    g_current_controller->opponent = g_player_controller;
    if (actor->kind == 0x12) g_current_controller->engage_blocked = 1;
    if (actor->kind == 0x11 || actor->kind == 0x1B || actor->kind == 0x1D)
        field_801AE548 = g_current_controller;
    actor->body_height = field_8009F748[actor->kind];
    actor->layer = field_802C0FF0;
    actor->texture_copy = texture;
    fighter_set_start_x(actor);
    actor_list_insert(actor, &active_actors);
    g_current_controller->trait_flags = 0;
    if ((short)mode == 1) g_current_controller->trait_flags = 0x400;
    *(short *)&actor->y = -0x200;
    actor->path_id = 0;
    actor->z = actor->previous_z = z;
    actor->y = actor->previous_y = y;
    actor->x = actor->previous_x = x;
    actor->velocity_x = 0;
    actor->velocity_y = 0;
    actor->render = 0x1040;
    actor->spawn_slot = tag;
    actor->flags |= 0x12;
    actor_clear_motion(actor);
    animation_rate_init(2);
    if (actor->kind == 7) RESUME_WITH_TARGET(enemy_enter_with_cameras);
    type = actor->kind;
    if ((type == 2) | (type == 5) || type == 15) actor->render |= 0x100;
    animation_start_primary(0);
    if (g_current_controller->field69C & 0x8000) RESUME_WITH_TARGET(fighter_wait_by_rope);
    field_802ECD90 = g_current_controller;
    actor_802E83DC = g_current_controller->actor;
    RESUME_WITH_TARGET(enemy_enter_with_cameras);
}
