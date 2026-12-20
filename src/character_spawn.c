#include "action_calls.h"
#include "restart.h"

extern void *fill_bytes_signed_count(void *, int, int);
extern Actor *fighter_create_from_selector(u16, u16, int, byte *, int);
extern void func_8002FE20(Actor *), animation_start_primary(short);
extern void func_800039AC(void), func_80003700(void);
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
extern void func_80003700(void);

void func_80071B20(void)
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
    mode = ((u16 *)&g_current_controller->records)[1];
    fill_bytes_signed_count(&g_current_controller->input, 0, 0xA0);
    g_current_controller->field69C = (int)stream;
    g_current_controller->field6A0 = field_800B9BDC;
    g_current_controller->field6D0 = g_current_controller->args[2];
    actor = fighter_create_from_selector(kind, 1, 0, *field_800B14C0[kind], 0);
    field_802C1BB8[g_current_controller->type] = actor;
    field_801114A8[g_current_controller->type] = g_current_controller;
    g_current_controller->actor = actor;
    g_current_controller->floor_y = y;
    g_current_controller->field654 = field_800A5F54[actor->field78];
    g_current_controller->field63C = player_actor;
    g_current_controller->field640 = g_player_controller;
    if (actor->field78 == 0x12) g_current_controller->field6AC = 1;
    if (actor->field78 == 0x11 || actor->field78 == 0x1B || actor->field78 == 0x1D)
        field_801AE548 = g_current_controller;
    actor->fieldD8 = field_8009F748[actor->field78];
    actor->layer = field_802C0FF0;
    actor->texture_copy = texture;
    func_8002FE20(actor);
    actor_list_insert(actor, &active_actors);
    g_current_controller->field6BC = 0;
    if ((short)mode == 1) g_current_controller->field6BC = 0x400;
    *(short *)&actor->y = -0x200;
    actor->fieldDC = 0;
    actor->z = actor->field40 = z;
    actor->y = actor->field3C = y;
    actor->x = actor->field38 = x;
    actor->field14 = 0;
    actor->phase = 0;
    actor->render = 0x1040;
    actor->fieldF8 = tag;
    actor->flags |= 0x12;
    actor_clear_motion(actor);
    animation_rate_init(2);
    if (actor->field78 == 7) RESUME_WITH_TARGET(func_800039AC);
    type = actor->field78;
    if ((type == 2) | (type == 5) || type == 15) actor->render |= 0x100;
    animation_start_primary(0);
    if (g_current_controller->field69C & 0x8000) RESUME_WITH_TARGET(func_80003700);
    field_802ECD90 = g_current_controller;
    actor_802E83DC = g_current_controller->actor;
    RESUME_WITH_TARGET(func_800039AC);
}
