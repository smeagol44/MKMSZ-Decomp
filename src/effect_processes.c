#include "action_calls.h"
#include "restart.h"
extern void animation_skip_phase(void), animation_play_secondary(u16, short), actor_apply_local_displacement(byte *, int, int);
extern void launch_staged_projectile(Process), func_8004D1BC(int, int, int, Actor *);
extern void wess_stop_sequence(int), func_80049FF4(void), func_8004B82C(void), func_8004BA4C(void);
extern void func_80064EC8(int, int, signed char, void *);
extern int wess_tag_status(int);
extern byte field_8009FA00[];
extern int field_800A1600, field_800A1604, field_80111DB8, field_802E7E08;
extern short field_80111F98;
extern byte field_802C1B88[];

void func_8004B1D0(void)
{
    Actor *actor = g_current_controller->actor;
    Actor *saved;
    if (controller_find_masked(0x700, 0xFFFF)) func_800328FC(g_current_controller->actor);
    if (g_current_controller->action == 0x20) func_800328FC(g_current_controller->actor);
    if (g_current_controller->field656 < 0x20) {
        field_800BF308 = 0;
        actor_set_input_map(actor, (int)field_8009FA00);
        RESUME_WITH_TARGET(func_80049FF4);
    }
    g_current_controller->field656 -= 0x20;
    func_8004D1BC(0, 0x20, 0, actor);
    field_800BF308 = 1;
    animation_play_secondary(4, 12);
    field_80111DB8 = 0x7000;
    field_802E7E08 = 0x55F0;
    if (wess_tag_status(7) == 3) wess_stop_sequence(7);
    func_80064EC8(0, 7, func_80064FA4(), field_802C1B88);
    field_800A1604 = 0;
    field_800A1600 = 2;
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    if (g_current_controller->actor->render & 0x10)
        g_current_controller->arg0 = g_current_controller->actor->x - 0x2A00;
    else
        g_current_controller->arg0 = g_current_controller->actor->x + 0x2A00;
    g_current_controller->records = (struct Pickup *)(g_current_controller->actor->y + 0x2D00);
    g_current_controller->args[0] = g_current_controller->actor->z;
    controller_clone_alloc(0x100, func_8004BA4C);
    actor_apply_local_displacement((byte *)g_current_controller->field648, 0xC0, 0x38);
    saved = g_current_controller->actor;
    g_current_controller->actor = (Actor *)g_current_controller->args[6];
    animation_advance((byte *)g_current_controller->actor);
    field_80111F98 = 0;
    g_current_controller->actor = saved;
    launch_staged_projectile(func_8004B82C);
    animation_select_stream(1, 12);
    animation_skip_phase();
    animation_skip_phase();
    animation_skip_phase();
    animation_play_phase(4);
    field_800BF308 = 0;
    actor_set_input_map(actor, (int)field_8009FA00);
    RESUME_WITH_TARGET(func_80049FF4);
}

extern void actor_render_descriptor_bind(Actor *, u32 *);
extern int palette_acquire(byte *, short, short);
extern int texture_acquire(short, short);
extern void actor_align_animation_helper(Actor *, Actor *), func_80034740(Actor *);
extern void func_80059BEC(void), func_80059C80(int);
extern int func_80059D6C(void);
extern int field_800B8CE0;
extern byte *field_80291C10;

void func_800598BC(void)
{
    byte *base = field_80291C10;
    Actor *source = g_current_controller->actor;
    int palette = palette_acquire(base + 0x45954, 0x100, 0);
    Actor *copy;
    Actor *actor;
    short i;
    g_current_controller->field680 = source->tag;
    animation_select_stream(0, 0);
    actor_from_selector((u32 *)base, 0, base, 1);
    copy = g_current_controller->actor;
    actor_align_animation_helper(g_player_controller->actor, copy);
    copy->z = g_player_controller->actor->z;
    copy->render = g_player_controller->actor->render;
    copy->field78 = g_player_controller->actor->field78;
    field_800B8CE0 = texture_acquire(0x80, 0x80);
    if (field_800B8CE0 < 0) controller_exit_current();
    g_current_controller->actor->texture_copy = field_800B8CE0;
    g_current_controller->floor_y = 0;
    g_current_controller->actor->fieldDC = 0;
    g_current_controller->actor->field14 = 0;
    g_current_controller->actor->phase = 0;
    g_current_controller->actor->flags = 2;
    g_current_controller->actor->fieldD8 = 0x6E;
    actor = g_current_controller->actor;
    actor->palette = palette - 0x80;
    g_current_controller->actor->step = 0x7851;
    func_80034740(actor);
    actor_list_insert(copy, &active_actors);
    actor_render_descriptor_bind(copy, source->descriptor);
    g_current_controller->arg0 = g_current_controller->actor->x;
    g_current_controller->records = (struct Pickup *)(g_current_controller->actor->y + 0x5000);
    g_current_controller->args[0] = g_current_controller->actor->z;
    controller_clone_alloc(0x100, func_8004BA4C);
    g_current_controller->args[6] = 10;
    do {
        actor_apply_local_displacement((byte *)copy, -3, 0);
        controller_wait(1);
    } while (--g_current_controller->args[6]);
    i = 0x2A;
    do {
        controller_wait(1);
        if ((u16)func_80059D6C() == 0x8000) RESUME(func_80059BEC);
    } while (--i > 0);
    func_80059C80(6);
    RESUME_WITH_TARGET(func_80059BEC);
}
