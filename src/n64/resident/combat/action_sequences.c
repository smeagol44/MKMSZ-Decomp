#include "actors.h"
#include "damage.h"

extern void controller_wait(int), animation_play_phase(u16);
extern byte *animation_select_stream(u16, short);
extern int animation_advance(byte *);
extern void animation_select_second_phase(int), animation_skip_phase(void);
extern signed char sfx_pan_from_view(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern int strike_test_contact_by_index(Actor *, int);
extern void actor_clear_motion(Actor *), fighter_show_in_front(void);
extern void actor_set_input_map(Actor *, int);
extern byte input_map_empty[];
extern Controller *controller_clone_alloc(int, Process);
extern Controller *controller_find_masked(u16, u16);
extern void camera_shake_single_tick(void), assassin_2_projectile(void), enemy_projectile_with_rebound(void);
void camera_shake_one_tick(void);

void action_begin(Actor *actor)
{
    int y;
    actor_clear_motion(actor);
    y = g_current_controller->floor_y;
    if (y >= 30000) y = actor->y;
    actor->y = y;
    actor->flags |= 4;
    fighter_show_in_front();
    g_current_controller->control_flags |= 0x10;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
}

static __inline__ void start_sound(void)
{
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
}

static __inline__ void start_child(int index, int argument)
{
    Controller *child;
    action_begin(g_current_controller->actor);
    start_sound();
    animation_select_stream(1, index);
    animation_play_phase(5);
    child = controller_clone_alloc(0x800, enemy_projectile_with_rebound);
    child->field698 = argument;
    animation_play_phase(5);
    controller_wait(30);
    animation_play_phase(4);
}

void grunt_1_throw_projectile(void) { start_child(0, 0); }
void grunt_1_throw_low_projectile(void) { start_child(1, 0x3000); }

/* Sample the low half until 0x8000 latches. All five waits still run. */
static __inline__ void sample_action(int sound, int index, int test, int delay)
{
    int i, result = 0x4000;
    action_begin(g_current_controller->actor);
    i = 0;
    start_sound();
    gameplay_sfx_wrapper(sound, 0, sfx_pan_from_view());
    animation_select_stream(0, index);
    animation_play_phase(3);
    do {
        if (result != 0x8000)
            result = strike_test_contact_by_index(g_current_controller->actor, test) & 0xFFFF;
        controller_wait(1);
        i++;
    } while (i < 5);
    if (result == 0x8000) controller_wait(delay);
    animation_play_phase(3);
}

void grunt_2_strike_record_3(void) { sample_action(2, 15, 3, 20); }
void grunt_2_strike_record_2(void) { sample_action(48, 14, 2, 30); }
void grunt_2_strike_record_0(void) { sample_action(48, 17, 0, 50); }

extern int player_floor_test(void);
extern void actor_install_reaction(int, Controller *);
extern void reaction_ground_pound_push(void);

void enemy_ground_pound(void)
{
    u16 damage = 15;
    action_begin(g_current_controller->actor);
    animation_select_stream(1, 8);
    animation_play_phase(8);
    controller_wait(20);
    animation_play_phase(5);
    gameplay_sfx_wrapper(0x128, 0, sfx_pan_from_view());
    camera_shake_one_tick();
    if (player_floor_test() == 0x4000) {
        sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_player_controller->actor->kind);
        controller_apply_damage(g_player_controller, &damage);
        actor_install_reaction((int)reaction_ground_pound_push, g_player_controller);
    }
    controller_wait(40);
    animation_play_phase(5);
}

extern void grunt_fire_shot(int, byte *, int);
extern byte field_800A0CF4[], field_800A0D94[], field_800A0E34[];
extern byte field_800A0ED4[], field_800A0F74[];

void grunt_fire_shot_record_4(void) { grunt_fire_shot(4, field_800A0CF4, 0); }
void grunt_fire_shot_record_1(void) { grunt_fire_shot(1, field_800A0D94, 0); }
void grunt_fire_shot_record_2(void) { grunt_fire_shot(2, field_800A0E34, 1); }
void grunt_fire_shot_record_5(void) { grunt_fire_shot(5, field_800A0ED4, 1); }
void grunt_fire_shot_record_3(void) { grunt_fire_shot(3, field_800A0F74, 2); }

static __inline__ void step(Actor *actor)
{
    animation_advance((byte *)actor);
    controller_wait(4);
}

static __inline__ void begin(Actor *actor, int index)
{
    int i = 0;
    start_sound();
    animation_select_stream(1, index);
    do {
        step(actor);
        i++;
    } while (i < 3);
    animation_advance((byte *)actor);
}

void assassin_2_strike(void)
{
    int i, result = 0x4000;
    Actor *actor = g_current_controller->actor;
    begin(actor, 5);
    i = 0;
    do {
        controller_wait(1);
        if (result == 0x4000)
            result = strike_test_contact_by_index(actor, 0x13) & 0xFFFF;
        i++;
    } while (i < 3);
    if (result == 0x8000) {
        camera_shake_one_tick();
        controller_wait(40);
        animation_select_second_phase(0x46);
        animation_skip_phase();
    } else {
        animation_select_second_phase(0x46);
    }
    animation_play_phase(6);
}

void assassin_2_throw_projectile(void)
{
    Actor *actor = g_current_controller->actor;
    animation_select_stream(1, 2);
    step(actor);
    step(actor);
    step(actor);
    animation_advance((byte *)actor);
    controller_clone_alloc(0x800, assassin_2_projectile);
    controller_wait(40);
    animation_select_second_phase(0x43);
    animation_play_phase(4);
}

void assassin_2_kick_pair(void)
{
    Actor *actor = g_current_controller->actor;
    int result;
    begin(actor, 6);
    strike_test_contact_by_index(actor, 0x16);
    controller_wait(4);
    start_sound();
    animation_select_second_phase(0x47);
    step(actor);
    step(actor);
    step(actor);
    animation_advance((byte *)actor);
    result = strike_test_contact_by_index(actor, 0x17) & 0xFFFF;
    controller_wait(4);
    if (result == 0x8000) controller_wait(30);
    animation_select_second_phase(0x47);
    animation_skip_phase();
    animation_play_phase(8);
}

void assassin_2_punch_pair(void)
{
    Actor *actor = g_current_controller->actor;
    begin(actor, 4);
    strike_test_contact_by_index(actor, 0x14);
    controller_wait(4);
    start_sound();
    animation_select_second_phase(0x45);
    step(actor);
    step(actor);
    animation_advance((byte *)actor);
    strike_test_contact_by_index(actor, 0x15);
    controller_wait(4);
    animation_select_second_phase(0x45);
    animation_skip_phase();
    animation_play_phase(4);
}

/* The clone inherits these words. The actor slot holds a sentinel here. */
void camera_shake_one_tick(void)
{
    Actor *actor = g_current_controller->actor;
    u32 a = g_current_controller->args[6], b = g_current_controller->args[7];
    g_current_controller->actor = (Actor *)1;
    g_current_controller->args[6] = 1;
    g_current_controller->args[7] = 1;
    if (!controller_find_masked(0x103, 0xFFFF))
        controller_clone_alloc(0x103, camera_shake_single_tick);
    g_current_controller->actor = actor;
    g_current_controller->args[6] = a;
    g_current_controller->args[7] = b;
}
