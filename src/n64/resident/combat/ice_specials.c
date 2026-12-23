/* Ice Blast, Ice Shower and the projectiles behind them. */
#include "action_calls.h"
#include "effect_spawn.h"
#include "stage_sound.h"
#include "actors.h"

extern void special_transfer(int);
extern short ice_direction;
extern void special_ice_shower(void);
extern void projectile_remove_actor_and_exit(Actor *);
extern u32 scene_actors;
extern void projectile_velocity_rate_setup(byte *actor, u32 velocity, u16 period);
extern int effect_spawn_x;
extern int effect_spawn_y;
extern int effect_spawn_z;
extern int mirror_frame_ticks;
extern int field_800A1604;
extern byte *player_package;
extern byte field_802C1B88[];
extern int strike_query(int, int);
extern void animation_play_primary(u16, short);
extern void actor_apply_local_displacement(byte *, int, int);
extern void model_launch_short_ice_quads(void);
extern void effect_create_mirrored_pair(void);
extern void special_ice_finish(void);
extern void special_ice_point_blank(int, int, int, int);
extern void special_ice_shot_flight(void);
extern void special_ice_impact_process(void);
extern void launch_staged_projectile(Process);
extern void action_begin_by_mode(int, int, int, Actor *);
extern void wess_stop_sequence(int);
extern int wess_tag_status(int);
/* Per-character word tables (indexed by actor kind). */
extern int *strike_lists_by_kind[];
/* Controller words 0x680-0x68B as written here (actors.h types 0x684 as a pointer). */
typedef struct {
    byte pad[0x680];
    int field680, field684, field688;
} ControllerWords680;
extern void controller_wait(int ticks);
extern void animation_play_phase(u16 ticks);
extern void animation_skip_phase(void);
extern int animation_advance(byte *);
extern int strike_test_contact_by_index(Actor *, int);
extern short field_800EEC20;
extern short D_802C19D4;
extern Controller *controller_clone_alloc(int type, Process entry);
extern int front_layer;
extern void actor_align_animation_helper(Actor *, Actor *);
extern Controller *controller_find_masked(u16 type, u16 mask);
extern int evaluate_power_tier(int);
extern int player_experience;
extern short floor_ice_active;
extern void set_actor_channels(Actor *a, int value);
extern void animation_rate_advance(void);
extern int actor_outside_padded_view(Actor *a);
extern void strike_store_record_pointer(int);
extern signed char sfx_pan_from_view(void);
extern void wess_queue_tag_update(int value, void *record);
extern int controller_opponent_side(Controller *);
extern void sfx_play_panned(int, int, int);
extern void model_launch_long_ice_quads(void);
extern void special_ice_clone_shatter(void);
extern int special_ice_clone_test_contact(void);
extern void controller_exit_current(void);

void special_ice_blast_entry(void)
{
    if (g_player_controller->actor->y < g_player_controller->floor_y)
{
        special_transfer(2);
    }
    ice_direction = 0;
    special_transfer(0);
}

void special_ice_up_entry(void)
{
    ice_direction = 1;
    special_transfer(0);
}

void special_ice_down_entry(void)
{
    ice_direction = 2;
    special_transfer(0);
}

int can_launch_ice_blast(void)
{
    Controller *g;
    Actor *a;

    if ((int)player_actor->velocity_y <= 0xB4782) {
        g = g_player_controller;
        if (!g->rope_attached) {
            a = g->actor;
            if (!a->path_id && g->mana >= 0x20) {
                if (a->y < g->floor_y) {
                    if (g_current_controller->action != 0x1A && !controller_find_masked(0x700, 0xFFFF)
                        && !floor_ice_active && evaluate_power_tier(player_experience) >= 4)
                        return 0x8000;
                } else {
                    if (g_current_controller->action != 0x1A && !controller_find_masked(0x700, 0xFFFF)
                        && !floor_ice_active && evaluate_power_tier(player_experience) > 0)
                        return 0x8000;
                }
            }
        }
    }
    return 0x4000;
}

/* Observed: checks the 0x700 tag and action 0x1A, charges mana (0x60 or
 * 0x20 depending on ice_direction), then for the mode in ice_direction (0-2,
 * others reset to 0) sets offsets, spawns effect_create_mirrored_pair and model_launch_short_ice_quads
 * clones at the computed position, sets up the attachment actor, and runs a
 * fixed animation/wait sequence before special_ice_finish.  The 0x688 store must
 * follow the effect_spawn_z store for the ROM schedule; mode 1 picks the
 * launch_staged_projectile process by strike_query == 0x8000 with two calls (cross-jumped). */
void special_ice_blast(void)
{
    Actor *self = g_current_controller->actor;
    Actor *saved_actor;
    u32 saved_arg;
    byte *saved_stream;
    Controller *c;
    short dx, dy;
    u16 state;
    int y;

    if (controller_find_masked(0x700, 0xFFFF) != 0)
        action_exit(g_current_controller->actor);
    if (g_current_controller->action == 0x1A)
        action_exit(g_current_controller->actor);
    if (ice_direction == 2) {
        if (g_current_controller->mana < 0x60)
            action_exit(g_current_controller->actor);
        g_current_controller->mana -= 0x60;
    } else {
        if (g_current_controller->mana < 0x20)
            action_exit(g_current_controller->actor);
        g_current_controller->mana -= 0x20;
    }
    if (ice_direction == 2)
        action_begin_by_mode(1, 0x22, 0, self);
    else
        action_begin_by_mode(1, 0x1A, 0, self);
    special_lock = 1;
    switch (ice_direction) {
    case 1:
        animation_play_primary(3, 0x2C);
        effect_spawn_x = 0x5DC0;
        effect_spawn_y = 0x1388;
        break;
    case 2:
        animation_play_primary(3, 0x2D);
        effect_spawn_x = 0x6590;
        effect_spawn_y = 0x84D0;
        break;
    case 0:
        animation_play_primary(3, 0x24);
        effect_spawn_x = 0x7000;
        effect_spawn_y = 0x55F0;
        break;
    default:
        ice_direction = 0;
        animation_play_primary(3, 0x24);
        effect_spawn_x = 0x7000;
        effect_spawn_y = 0x55F0;
        break;
    }
    if (wess_tag_status(7) == 3)
        wess_stop_sequence(7);
    sfx_play_tagged(0, 7, sfx_pan_from_view(), field_802C1B88);
    saved_arg = g_current_controller->args[6];
    saved_stream = g_current_controller->stream;
    g_current_controller->stream = (byte *)0xF88;
    g_current_controller->args[6] = (u32)player_package;
    g_current_controller->args[7] = 6;
    field_800A1604 = 0;
    mirror_frame_ticks = 2;
    if (self->render & 0x10)
        effect_spawn_x = ((ControllerWords680 *)g_current_controller)->field680 = g_current_controller->actor->x - effect_spawn_x;
    else
        effect_spawn_x = ((ControllerWords680 *)g_current_controller)->field680 = g_current_controller->actor->x + effect_spawn_x;
    y = g_current_controller->actor->y + effect_spawn_y;
    ((ControllerWords680 *)g_current_controller)->field684 = y;
    effect_spawn_y = y;
    effect_spawn_z = g_current_controller->actor->z;
    ((ControllerWords680 *)g_current_controller)->field688 = 0xF0;
    controller_clone_alloc(0x100, effect_create_mirrored_pair);
    g_current_controller->stream = saved_stream;
    c = controller_clone_alloc(0x100, model_launch_short_ice_quads);
    c->arg0 = effect_spawn_x;
    c->arg1 = (struct Pickup *)(effect_spawn_y - 0xD600);
    c->args[0] = effect_spawn_z;
    g_current_controller->args[6] = saved_arg;
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    switch (ice_direction) {
    case 0:
        dx = 0xD8;
        g_current_controller->attachment->roll = 0;
        g_current_controller->attachment->draw_offset_x = 0;
        g_current_controller->attachment->draw_offset_y = 0;
        dy = 0x54;
        break;
    case 1:
        g_current_controller->attachment->roll = -0x200;
        g_current_controller->attachment->draw_offset_x = -0x6C;
        g_current_controller->attachment->draw_offset_y = 0;
        dx = 0xB8;
        dy = 0x16;
        if (g_current_controller->actor->render & 0x10) {
            g_current_controller->attachment->roll = 0x200;
            g_current_controller->attachment->draw_offset_x = 0x6C;
        }
        break;
    case 2:
        g_current_controller->attachment->roll = 0x200;
        g_current_controller->attachment->draw_offset_x = -0x6C;
        g_current_controller->attachment->draw_offset_y = 0;
        dx = -0x7C;
        dy = 0;
        if (g_current_controller->actor->render & 0x10) {
            g_current_controller->attachment->roll = -0x200;
            g_current_controller->attachment->draw_offset_x = 0x6C;
        }
        break;
    }
    actor_apply_local_displacement((byte *)g_current_controller->attachment, dx, dy);
    if (ice_direction == 0) {
        special_ice_point_blank(7, 0x12, -0x48, 0x2D);
    } else {
        saved_actor = g_current_controller->actor;
        g_current_controller->actor = (Actor *)g_current_controller->args[6];
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->actor = saved_actor;
    }
    if (ice_direction == 1) {
        g_current_controller->actor->tag = 0x700;
        state = strike_query(strike_lists_by_kind[g_current_controller->actor->kind][0x6C / 4], 0);
        if (state == 0x8000)
            launch_staged_projectile(special_ice_impact_process);
        else
            launch_staged_projectile(special_ice_shot_flight);
        g_current_controller->actor->tag = 0;
    } else {
        launch_staged_projectile(special_ice_shot_flight);
    }
    animation_advance((byte *)g_current_controller->actor);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(2);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(5);
    special_ice_finish();
}

void special_ice_impact(void)
{
    Controller *c;
    Controller *clone;
    byte *stream;
    int a, b;

    g_current_controller->field69C = 0x100;
    sfx_play_panned(1, 0, field_802C1B88[5]);
    c = g_current_controller;
    stream = c->stream;
    a = c->arg0;
    b = (int)c->arg1;
    field_800A1604 = 1;
    mirror_frame_ticks = 4;
    c->stream = (byte *)0xF88;
    c->args[7] = 7;
    c->args[6] = player_package;
    c->field688 = 0xF0;
    effect_spawn_x = a;
    effect_spawn_y = b;
    effect_spawn_z = c->args[0];
    c->field680 = a;
    c->field684 = (Controller *)b;
    controller_clone_alloc(0x100, (Process)effect_create_mirrored_pair);
    g_current_controller->stream = stream;
    clone = controller_clone_alloc(0x100, (Process)model_launch_long_ice_quads);
    clone->arg0 = effect_spawn_x;
    clone->arg1 = (struct Pickup *)(effect_spawn_y - 0xD600);
    clone->args[0] = effect_spawn_z;
    controller_exit_current();
}

void special_ice_impact_process(void)
{
    Actor *self;
    byte *saved_stream;
    Controller *c;
    int y, x, z;
    Actor *a;

    g_current_controller->field69C = 0x100;
    self = g_current_controller->actor;
    sfx_play_panned(1, 0, field_802C1B88[5]);
    g_current_controller->action = 0x500;
    a = g_current_controller->actor;
    a->velocity_y = 0;
    a->velocity_x = 0;
    y = self->y;
    if (ice_direction == 1)
        y = g_current_controller->actor->y - 0x1E00;
    else if (ice_direction == 2)
        y += 0xC800;
    x = g_player_controller->opponent_actor->x;
    self->y = y;
    self->x = x;
    saved_stream = g_current_controller->stream;
    g_current_controller->stream = (byte *)0xF88;
    g_current_controller->args[6] = (u32)player_package;
    g_current_controller->args[7] = 7;
    field_800A1604 = 1;
    mirror_frame_ticks = 4;
    if (g_current_controller->actor->render & 0x10)
        effect_spawn_x = self->x + 0x3200;
    else
        effect_spawn_x = self->x - 0x3200;
    z = g_current_controller->actor->z;
    effect_spawn_y = y;
    ((ControllerWords680 *)g_current_controller)->field684 = y;
    ((ControllerWords680 *)g_current_controller)->field680 = effect_spawn_x;
    ((ControllerWords680 *)g_current_controller)->field688 = 0xF0;
    effect_spawn_z = z;
    controller_clone_alloc(0x100, effect_create_mirrored_pair);
    g_current_controller->stream = saved_stream;
    c = controller_clone_alloc(0x100, model_launch_long_ice_quads);
    c->arg0 = effect_spawn_x;
    c->arg1 = (struct Pickup *)(effect_spawn_y - 0xD600);
    c->args[0] = effect_spawn_z;
    projectile_remove_actor_and_exit(self);
}

void special_ice_shower_far(void)
{
    if (controller_opponent_side(g_current_controller) == 0x8000)
        g_current_controller->args[7] = 0x56;
    else
        g_current_controller->args[7] = -0x56;
    special_ice_shower();
}

void special_ice_shower_near(void)
{
    if (controller_opponent_side(g_current_controller) == 0x4000)
        g_current_controller->args[7] = 0x56;
    else
        g_current_controller->args[7] = -0x56;
    special_ice_shower();
}

void special_ice_shower_on_opponent(void)
{
    g_current_controller->args[7] = 0;
    special_ice_shower();
}

void special_ice_shower_projectile(void)
{
    Actor *a = g_current_controller->actor;
    short limit;
    animation_skip_phase();
    *(short *)&a->x = *(short *)&g_current_controller->opponent_actor->x + g_current_controller->args[7];
    animation_advance((byte *)a);
    *(short *)&a->y = D_802C19D4 - 0x196;
    controller_wait(8);
    limit = field_800EEC20 - 0xB4;
    a->velocity_y = 0xA570A;
    *(short *)&a->y += 0xF0;
    do {
        controller_wait(1);
        if ((u16)strike_test_contact_by_index(a, 0x12) == 0x8000) {
            a->velocity_y = 0x3C28F;
            animation_play_phase(3);
            projectile_remove_actor_and_exit(a);
        }
    } while (*(short *)&a->y < limit);
    a->velocity_y = 0;
    a->velocity_x = 0;
    *(short *)&a->y = limit;
    animation_play_phase(3);
    projectile_remove_actor_and_exit(a);
}

/* Requires a free controller and the staged actor in args[6]. The
 * parent relinquishes attachment after the child receives that actor. */
void launch_staged_projectile(Process entry)
{
    Controller *c = controller_clone_alloc(0x700, entry);
    register Controller *g __asm__("$4") = g_current_controller;
    c->opponent_actor = g->opponent_actor;
    c->opponent = g->opponent;
    c->actor = (Actor *)g->args[6];
    c->actor->tag = 0x700;
    c->input = 0;
    g->attachment = 0;
}

int projectile_run_flight(Actor *actor, u16 arg)
{
    int n = 0x40;
    u16 r;
    g_current_controller->field680 = g_current_controller->args[4];
    strike_store_record_pointer(arg);
    do {
        controller_wait(1);
        field_802C1B88[5] = sfx_pan_from_view();
        wess_queue_tag_update(7, field_802C1B88);
        animation_rate_advance();
        if (actor_outside_padded_view(g_current_controller->actor))
            projectile_remove_actor_and_exit(actor);
        if (n-- < 0)
            projectile_remove_actor_and_exit(actor);
        if (g_current_controller->field680)
            ((Process)g_current_controller->field680)();
        strike_store_record_pointer(arg);
        r = strike_test_contact_by_index(actor, arg);
        set_actor_channels(g_current_controller->actor, n * 2);
    } while (r == 0x4000);
    return r;
}

void projectile_setup_rate_from_velocity(byte *arg0)
{
    int var_a1;

    var_a1 = (*(int *)((byte *)arg0 + 0x14));
    if (var_a1 < 0) {
        var_a1 = -var_a1;
    }
    projectile_velocity_rate_setup(arg0, (u32) var_a1, g_current_controller->animation_period);
}

void projectile_remove_and_exit(void)
{
    projectile_remove_actor_and_exit(g_current_controller->actor);
}

/* The only caller below passes one of the four arguments. */
Actor *projectile_stage_actor();

void player_stage_second_actor(int arg0)
{
    byte *temp_s1;

    temp_s1 = g_current_controller->stream;
    animation_select_stream(0U, 0x27);
    g_current_controller->args[7] = (u32) g_current_controller->stream;
    projectile_stage_actor(arg0);
    actor_list_insert((Actor *) g_current_controller->args[6], (Actor **) &scene_actors);
    g_current_controller->stream = temp_s1;
}

Actor *projectile_stage_actor(Actor *a, int arg1, int arg2, Controller *owner)
{
    Controller *g = g_current_controller;
    Actor *prev = g->actor;
    Actor *old;
    g->args[6] = (u32)prev;
    g->actor->owner = owner;
    g->actor = a;
    old = prev;
    old->kind = a->kind;
    g->attachment = old;
    old->layer = front_layer + 1;
    if (a->tag == 1) old->tag = 0x700; else old->tag = 0x800;
    actor_align_animation_helper(a, old);
    g_current_controller->args[6] = (u32)old;
    return old;
}

void special_ice_clone_shake(short count)
{
    Actor *actor = g_current_controller->actor;
    short i;

    do {
        actor->x += 0x300;
        i = 3;
        do {
            controller_wait(1);
            if ((u16)special_ice_clone_test_contact() == 0x8000) {
                special_ice_clone_shatter();
            }
        } while (--i > 0);
        actor->x -= 0x300;
        i = 3;
        do {
            controller_wait(1);
            if ((u16)special_ice_clone_test_contact() == 0x8000) {
                special_ice_clone_shatter();
            }
        } while (--i > 0);
    } while (--count > 0);
}
