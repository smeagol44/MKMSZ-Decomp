#include "actors.h"

extern void controller_wait(int), controller_remove(Controller *), controller_exit_current(void);
extern Controller *controller_clone_alloc(int, Process);
extern void texture_release(int);
extern int palette_acquire(byte *, short, short), texture_acquire(short, short);
extern int animation_advance(byte *);
extern void actor_set_input_map(Actor *, int), actor_clear_motion(Actor *);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16), animation_rate_init(u16);
extern void animation_skip_phase(void), animation_start_primary(short), animation_step_secondary_at_word(u16, short);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern signed char sfx_pan_from_view(void);
extern void player_set_horizontal_velocity(Actor *, u32);
extern void sfx_play_player_2_or_1d(void), action_begin(Actor *);
extern short field_802ECCC8, field_800C11B4;
extern byte input_map_empty[], input_map_standing[];

void player_enter_crouch(void)
{
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    actor_clear_motion(g_current_controller->actor);
    animation_select_stream(0, 4);
    g_current_controller->action = 0x302;
    animation_play_phase(2);
}

void player_enter_crouch_block(void)
{
    actor_clear_motion(g_current_controller->actor);
    animation_select_stream(0, 6);
    g_current_controller->action = 0x701;
    animation_play_phase(3);
}

/* Run animation and speed share the facing test. Kind 10 also gets a
 * sound call and the faster of the two magnitudes. */
void actor_start_run(void)
{
    int speed = 0x90000;
    Actor *actor;
    if (g_current_controller->actor->kind == 10) {
        speed = 0xB0000;
        sfx_play_random_sound(0x17D, 1, 0, sfx_pan_from_view());
    }
    g_current_controller->action = 0x30E;
    animation_select_stream(0, 0x2B);
    animation_rate_init(2);
    actor = g_current_controller->actor;
    {
        int velocity = -speed;
        if (!(actor->render & 0x10)) velocity = speed;
        player_set_horizontal_velocity(actor, velocity);
    }
}

static __inline__ void step101(void)
{
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    g_current_controller->action = 0x101;
    animation_play_phase(4);
}

void fighter_play_two_jabs(void)
{
    animation_select_stream(0, 14);
    step101();
    step101();
}

void fighter_turn_in_place(void)
{
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    actor_clear_motion(g_current_controller->actor);
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    animation_select_stream(0, 3);
    animation_play_phase(2);
}

void actor_release_attachment(Controller *c);

void fighter_enter_block(void)
{
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    actor_release_attachment(g_current_controller);
    actor_clear_motion(g_current_controller->actor);
    animation_select_stream(0, 12);
    g_current_controller->action = 0x700;
    animation_play_phase(3);
}

void actor_release_attachment(Controller *c)
{
    Controller *other;
    g_current_controller->floor_y = 0x1000000;
    if (c->rope_attached) {
        other = c->rope_partner;
        if (other) {
            other->rope_partner = 0;
            c->rope_cooldown = 12;
        }
    }
    if (c == g_player_controller) c->field69C = 0;
    c->rope_partner = 0;
    c->rope_attached = 0;
}

void actor_restore_normal_input(void)
{
    actor_set_input_map(g_current_controller->actor, (int)input_map_standing);
}

/* The second attachment alone honors render bit 7. Unlink before
 * reading the controller field, even when the texture was retained. */
void actor_remove_attachments(void)
{
    Actor *a = g_current_controller->attachment;
    if (a) {
        if (a->owned_texture) texture_release(a->owned_texture);
        actor_list_remove(a, &active_actors);
        g_current_controller->attachment = 0;
        if (a->owner) controller_remove(a->owner);
    }
    a = g_current_controller->second_attachment;
    if (a) {
        if (a->owned_texture && !(a->render & 0x80)) texture_release(a->owned_texture);
        actor_list_remove(a, &active_actors);
        g_current_controller->second_attachment = 0;
        if (a->owner) controller_remove(a->owner);
    }
}

typedef struct { short index, active, size, field6; } PaletteView;
extern PaletteView actor_palette_table[];
extern u32 field_800B1448[];

void actor_apply_frozen_palette(void)
{
    Actor *a = g_current_controller->actor;
    u16 id = palette_acquire(a->base + field_800B1448[a->kind] + 4, 256, 0) - 0x80;
    a->palette = id;
    a->palette_active = actor_palette_table[(short)id].active;
    a->render &= ~0x1000;
#define RESET_CHANNEL(i) \
    g_current_controller->actor->channels[2][i] = -128; \
    g_current_controller->actor->channels[0][i] = -128; \
    g_current_controller->actor->channels[1][i] = -128
    RESET_CHANNEL(0);
    RESET_CHANNEL(1);
    RESET_CHANNEL(2);
    RESET_CHANNEL(3);
#undef RESET_CHANNEL
}

extern int fighter_is_low(void);
int player_is_low(void)
{
    Controller *current = g_current_controller;
    Actor *a = current->actor;
    int result;
    g_current_controller = g_player_controller;
    g_current_controller->actor = g_player_controller->actor;
    result = fighter_is_low() & 0xFFFF;
    g_current_controller = current;
    current->actor = a;
    return result;
}

u32 controller_other_player_action(Controller *c)
{
    Controller *player = g_player_controller;
    if (c == player) return 0;
    if (!player) return 0;
    return player->action;
}

void animation_step_back_two_frames(int start)
{
    int next = (int)g_current_controller->stream - 24;
    g_current_controller->stream = (byte *)next;
    if (next < start) g_current_controller->stream = (byte *)(start + 84);
    animation_advance((byte *)g_current_controller->actor);
}

extern void effect_play_over_player(void), enemy_ground_strike_process(void), enemy_end_action(void);
void player_show_paired_overlay_effects(void)
{
    int id = texture_acquire(76, 64);
    if (id > 0) {
        u32 saved = g_current_controller->args[4];
        g_current_controller->args[1] = 16;
        g_current_controller->args[2] = 3;
        g_current_controller->args[3] = 1;
        g_current_controller->args[4] = id;
        controller_clone_alloc(0x100, effect_play_over_player);
        g_current_controller->args[1] = 0;
        controller_clone_alloc(0x100, effect_play_over_player);
        g_current_controller->args[4] = saved;
    }
}

void enemy_launch_ground_strike(void)
{
    sfx_play_random_sound(0x107, 5, 0, sfx_pan_from_view());
    animation_select_stream(1, 2);
    animation_play_phase(3);
    controller_clone_alloc(0x800, enemy_ground_strike_process);
    animation_select_stream(1, 2);
    animation_skip_phase();
    animation_play_phase(3);
    animation_step_secondary_at_word(8, 2);
    controller_wait(30);
    enemy_end_action();
}

extern int action_run_strike_window(int, int, int, int, int, int);
extern u16 strike_was_blocked;
extern void combo_finish(void);

void fire_god_uppercut(void)
{
    Actor *a = g_current_controller->actor;
    action_begin(a);
    sfx_play_random_sound(0x14B, 2, 0, sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_start_primary(0x4B);
    controller_wait(1);
    animation_advance((byte *)a);
    controller_wait(1);
    g_current_controller->strike_index = 12;
    action_run_strike_window(0, 2, 0x10E, 0x4B, 1, 12);
    g_current_controller->action = 0x603;
    if (strike_was_blocked == 1) controller_wait(10);
    g_current_controller->action = 0x603;
    animation_play_phase(4);
    combo_finish();
}

/* Removal skips the current controller. Recycle the actor before the
 * final self-removal, which hands control back to the dispatcher. */
void projectile_remove_actor_and_exit(Actor *actor)
{
    controller_remove(actor->owner);
    actor_list_remove(actor, &active_actors);
    controller_exit_current();
}
