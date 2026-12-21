#include "action_calls.h"
#include "damage.h"
#include "motion_status.h"
#include "paired_animation.h"
extern void func_80053028(int, int, int, int), func_80032734(Controller *, Actor *, int),
    animation_play_primary(u16, short);
extern int func_80052788(Controller *, int, int), func_80055FBC(void),
    func_8002B6F4(Controller *);
extern void func_80052EA8(void), func_80053A98(void),
    actor_align_animation_helper(Actor *, Actor *);
extern void func_800572C4(Actor *), func_80057478(Actor *), func_80053410(void),
    func_80053520(void), func_80031F70(Actor *, u32);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short), texture_release(int);
extern byte *pickup_resources, field_800B1358[];
extern int field_800B8CE0;
typedef struct {
    u16 count;
    byte pad2[6];
} CounterView;
extern CounterView field_801AE724[];
extern void func_800546E8(void), func_80054038(void), func_80054218(int), func_80034658(void),
    func_800541D4(void);
extern void func_8004BA4C(void);
void func_8005163C(void)
{
    func_80053028(0, (int)func_800533C8, 0, 0);
    g_current_controller->actor->flags |= 4;
    func_80032734(g_current_controller, g_current_controller->actor, 0x1cccc);
    animation_play_primary(4, 28);
    action_exit(g_current_controller->actor);
}
void func_80052700(int threshold)
{
    int limit = 130;
    if (g_current_controller->actor->field78 == 11) limit = 260;
    if ((u16)func_80052788(g_current_controller, limit, 0) == 0x8000 &&
        g_current_controller->field6CC >= (u32)(u16)threshold)
        install_action(g_current_controller->field640, func_80052EA8);
}
void func_80052D78(int first, int second)
{
    int threshold = second;
    if ((u16)func_80055FBC() == 0x8000 && func_8002B6F4(g_current_controller) == 0x4000)
        threshold = first;
    if (g_current_controller->field6CA >= (u32)(u16)threshold) {
        if ((u16)func_80052788(g_current_controller, 130, 0) == 0x4000) {
            g_current_controller->arg0 = 0x34333;
            func_800534BC();
            return;
        }
        actor_restart_linked_action(0, func_80052EA8);
        func_80053A98();
    }
}
void func_80052FD8(void)
{
    Controller *c = g_current_controller;
    Actor *other = c->field648;
    if (other) {
        other->field14 = c->actor->field14;
        other->phase = c->actor->phase;
        actor_align_animation_helper(c->actor, other);
    }
}
void func_800533C8(void)
{
    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    func_80053410();
}
void func_800534BC(void)
{
    func_800572C4(g_current_controller->actor);
    func_80032734(g_current_controller, g_current_controller->actor,
                  g_current_controller->arg0);
    animation_play_primary(6, 32);
    action_exit(g_current_controller->actor);
}
void func_800536B0(void)
{
    Actor *a = g_current_controller->actor;
    func_80053520();
    func_80031F70(a, g_current_controller->args[6]);
}
void func_80053CCC(int duration)
{
    animation_advance((byte *)g_current_controller->actor);
    g_current_controller->field6DE = 18;
    controller_wait((u16)duration);
    g_current_controller->field6DE = 0;
}
void func_80053D28(void)
{
    func_80057478(g_current_controller->actor);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0, 0x7851, 5, 30);
    if (g_current_controller->actor->field78 != 29) func_80054158();
}
void func_80053DA8(void)
{
    Actor *a = g_current_controller->actor;
    short palette;
    controller_wait(60);
    palette = palette_acquire(field_800B1358, 256, 0);
    a->palette = palette - 128;
    a->base = pickup_resources;
    g_current_controller->stream = pickup_resources + *(int *)(pickup_resources + 40);
    gameplay_sfx_wrapper(71, 0, func_80064FA4());
    animation_play_phase(6);
    field_801AE724[a->fieldF8].count--;
    palette_release(palette);
    actor_list_remove(a, &active_actors);
    controller_exit_current();
}
void func_80054158(void)
{
    func_800546E8();
    animation_select_second_phase(30);
    animation_play_phase(4);
    controller_wait(3);
    if (g_current_controller == g_player_controller && !g_current_controller->field654) {
        g_current_controller->action = 0x509;
        action_exit(player_actor);
    }
    func_80054038();
    func_80054218(0x21);
}
void func_80055B18(void)
{
    g_current_controller->actor->render |= 0x1000;
    g_current_controller->field6B8 = 0;
    func_80034658();
    if (controller_motion_status(g_current_controller->actor) == MOTION_STATUS_CLEAR) {
        action_exit(g_current_controller->actor);
        return;
    }
    g_current_controller->action = 0x503;
    func_80057478(g_current_controller->actor);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, 0xf0a3, 0x7851, 5, 30);
    func_800541D4();
}
void func_80055E54(int threshold)
{
    u16 saved = g_current_controller->field6CC;
    g_current_controller->field6CC = g_current_controller->field6CA;
    func_80052700((u16)threshold);
    g_current_controller->field6CC = saved;
}
void func_80055F08(void)
{
    g_current_controller->args[7] = controller_other_player_action(g_current_controller);
    do {
        g_current_controller->field6DE = 10;
        controller_wait(2);
        g_current_controller->field6DE = 0;
    } while (controller_other_player_action(g_current_controller) == g_current_controller->args[7]);
}
void func_80059BEC(void)
{
    g_current_controller->arg0 = g_current_controller->actor->x;
    g_current_controller->records =
        (struct Pickup *)((u32)g_current_controller->actor->y + 0x5000);
    g_current_controller->args[0] = g_current_controller->actor->z;
    controller_clone_alloc(0x100, func_8004BA4C);
    controller_wait(6);
    texture_release(field_800B8CE0);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

extern void actor_prioritize_current_draw(void);
extern void func_800556A4(void);
extern void func_8005B754(void), actor_flip_facing(byte *);
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
void func_8005B000(void)
{
    u16 damage;
    Actor *a = g_current_controller->actor;
    throw_prepare_ground_pair(a);
    player_actor->flags |= 0x80;
    animation_play_throw_start(3);
    controller_wait(3);
    animation_step_pair();
    controller_wait(8);
    actor_prioritize_current_draw();
    animation_play_paired_phase(5);
    gameplay_sfx_wrapper(16, 0, func_80064FA4());
    gameplay_sfx_wrapper(35, 0, func_80064FA4());
    if (g_current_controller == g_player_controller) pad_schedule_pulses(25, 30, 15, 3, 0, 6, 5, 6);
    damage = 15;
    controller_apply_damage(g_player_controller, &damage);
    func_800556A4();
    animation_play_paired_phase(5);
    gameplay_sfx_wrapper(16, 0, func_80064FA4());
    gameplay_sfx_wrapper(35, 0, func_80064FA4());
    if (g_current_controller == g_player_controller) pad_schedule_pulses(25, 30, 15, 3, 0, 6, 5, 6);
    damage = 15;
    controller_apply_damage(g_player_controller, &damage);
    func_800556A4();
    animation_play_paired_phase(5);
    player_actor->flags &= ~0x80;
    throw_release_partner(func_8005B754);
    controller_wait(12);
    animation_advance((byte *)a);
    controller_wait(5);
    actor_flip_facing((byte *)a);
    action_exit(a);
}
void throw_hold_partner(short action)
{
    g_current_controller->action = action;
    actor_restart_linked_action(1, throw_wait_for_action_change);
    g_current_controller->field640->args[7] = (u16)action;
}
byte *throw_resolve_target_stream(int bank, short index)
{
    Controller *saved = g_current_controller, *target;
    byte *old = field_802C194C->stream, *result;
    g_current_controller = field_802C194C;
    animation_select_stream(bank, index);
    target = g_current_controller;
    result = target->stream;
    g_current_controller = saved;
    target->stream = old;
    return result;
}
void func_80063B74(Controller *c)
{
    actor_list_remove(c->actor, &active_actors);
    controller_remove(c);
}

extern void emit_particles_at_owner(void), func_80040520(void), sfx_stop_descriptor(int);
extern void func_8002B74C(void), animation_skip_phase(void);

void func_800405CC(void)
{
    u16 damage = 30;
    Controller *child;
    int pass, step;
    field_802C194C = g_player_controller;
    pass = 0;
    throw_prepare_ground_pair(g_current_controller->actor);
    g_current_controller->args[7] = (u32)throw_resolve_target_stream(1, 10);
    controller_apply_damage(g_player_controller, &damage);
    func_80064B00(11, 0, func_80064FA4(), g_current_controller->actor->field78);
    gameplay_sfx_wrapper(0x144, 0, func_80064FA4());
    animation_select_stream(1, 0);
    animation_play_phase(3);
    controller_wait(3);
    func_8002B74C();
    animation_play_paired_phase(7);
    g_current_controller->args[7] = (u32)throw_resolve_target_stream(0, 32) + 28;
    gameplay_sfx_wrapper(0x15E, 0, func_80064FA4());
    child = controller_clone_alloc(0x100, emit_particles_at_owner);
    child->field680 = 20;
    child->field684 = g_player_controller;
    do {
        animation_select_stream(1, 0);
        step = 0;
        animation_skip_phase();
        animation_skip_phase();
        do {
            step++;
            animation_step_pair();
            controller_wait(7);
        } while (step < 5);
        pass++;
    } while (pass < 3);
    throw_release_partner(func_80040520);
    controller_wait(30);
    sfx_stop_descriptor(0x144);
    animation_play_phase(8);
    controller_wait(30);
}

extern void func_80057AD0(void), func_80053C0C(int, int, int);

void func_80057D64(void)
{
    Controller *child;
    func_80053028(1, 0, 0, 0);
    func_80057AD0();
    child = controller_clone_alloc(0x100, emit_particles_at_owner);
    child->field680 = 5;
    child->field684 = g_player_controller;
    func_80032734(g_current_controller, g_current_controller->actor, 0x64CCC);
    func_80053C0C(12, 3, 2);
    g_current_controller->arg0 = 0x39999;
    func_800534BC();
}

#include "restart.h"
extern void func_8004E2D4(void), func_8004E3F0(void), func_80051B10(void);
extern void func_80064D08(int, int, int, signed char);
extern int texture_acquire(short, short);
extern void enemy_poll_reactions(void);
extern void func_80062448(void);

void func_800518AC(void)
{
    if (g_current_controller->actor->field78 == 8 ||
        (g_current_controller != g_player_controller && !g_current_controller->field654)) {
        RESUME_WITH_TARGET(func_8004E2D4);
    }
    if (g_current_controller->action == 0x30F) {
        RESUME_WITH_TARGET(func_8004E3F0);
    }
    if (g_current_controller->field63C->field78 == 15)
        func_80064D08(0x185, 3, 0, func_80064FA4());
    else
        func_80064D08(3, 2, 0, func_80064FA4());
    func_80064B00(9, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_800572C4(g_current_controller->actor);
    func_80057478(g_current_controller->actor);
    func_80053028(0, (int)func_800533C8, 2, 0);
    RESUME_WITH_TARGET(func_80051B10);
}

void func_80051B10(void)
{
    if (g_current_controller->actor->field78 == 11) {
        int texture = texture_acquire(64, 64);
        if (texture > 0) {
            g_current_controller->arg0 = g_current_controller->actor->x;
            g_current_controller->records = (struct Pickup *)g_current_controller->actor->y;
            g_current_controller->args[0] = g_current_controller->actor->z;
            g_current_controller->args[1] = 16;
            g_current_controller->args[2] = 3;
            g_current_controller->args[3] = 1;
            g_current_controller->args[4] = texture;
            controller_clone_alloc(0x100, func_80062448);
            g_current_controller->args[1] = 0;
            controller_clone_alloc(0x100, func_80062448);
        }
    }
    animation_play_primary(5, 31);
    func_800546E8();
    if ((u16)func_80055FBC() == 0x4000) {
        g_current_controller->field6A4 = 0;
        if (g_current_controller->actor->field78 == 11) {
            animation_play_phase(3);
            action_exit(g_current_controller->actor);
        }
        enemy_poll_reactions();
        controller_wait(1);
        enemy_poll_reactions();
        controller_wait(1);
        enemy_poll_reactions();
        controller_wait(1);
    } else {
        animation_play_phase(4);
    }
    func_80054038();
    func_80054218(34);
}

extern void func_80064B98(int, int, int, int, int);

void func_8004E2D4(void)
{
    Actor *actor = g_current_controller->actor;
    func_800572C4(actor);
    func_80057478(g_current_controller->actor);
    func_80064B98(19, 2, 0, func_80064FA4(), g_current_controller->field63C->field78);
    func_80064B00(9, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80053028(0, 0, 2, 0);
    g_current_controller->action = 0x50B;
    func_80032734(g_current_controller, actor, 0x39999);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 0x32666, -0x5A3D7, 0x5A3D, 4, 30);
    func_800541D4();
}

void func_8004E3F0(void)
{
    Controller *c = g_current_controller;
    Actor *actor = c->actor;
    if (actor->fieldE8) {
        actor->fieldE8 = 0;
        c->actor->y += 0x800;
        c->actor->field3C += 0x800;
    }
    func_80064B98(19, 2, 0, func_80064FA4(), g_current_controller->field63C->field78);
    func_80064B00(9, 0, func_80064FA4(), g_current_controller->actor->field78);
    {
        Controller *current = g_current_controller;
        int x = actor->x;
        current->args[6] = actor->render & 0x10 ? x - 1 : x + 1;
    }
    func_80053028(2, 0, 0, 0);
    actor->flags |= 0x100;
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(actor, 0x59999, -0x5A3D7, 0x5A3D, 4, 30);
    func_800541D4();
}

extern byte *field_8010BCF0;

/* The clone copies x, y and z through slots +6F4, +6F8 and +6FC.
 * The middle word carries a pickup pointer in other processes. */
void func_80062448(void)
{
    /* Materialize the offset before the base load, as required by this schedule. */
    register u32 offset __asm__("$4") = 0x8738;
    int palette = palette_acquire(field_8010BCF0 + offset, 256, 0);
    actor_from_selector((u32 *)field_8010BCF0 + g_current_controller->args[2], 0,
                        field_8010BCF0, 1);
    g_current_controller->actor->texture_copy = g_current_controller->args[4];
    g_current_controller->actor->x = g_current_controller->arg0;
    g_current_controller->actor->y = (int)g_current_controller->records;
    g_current_controller->actor->z = g_current_controller->args[0];
    g_current_controller->floor_y = 0;
    g_current_controller->actor->fieldDC = 0;
    g_current_controller->actor->field14 = 0;
    g_current_controller->actor->phase = 0;
    g_current_controller->actor->render = g_current_controller->args[1] | 0x1040;
    g_current_controller->actor->flags = 2;
    g_current_controller->actor->fieldD8 = 0;
    g_current_controller->actor->palette = palette - 128;
    g_current_controller->actor->step = 0x7851;
    g_current_controller->actor->flags |= 0x2000;
    actor_list_insert(g_current_controller->actor, &active_actors);
    animation_select_stream(0, (short)g_current_controller->args[2]);
    animation_play_phase(g_current_controller->args[3]);
    texture_release(g_current_controller->args[4]);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
