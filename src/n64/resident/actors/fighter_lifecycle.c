/* Creating the player and opponents, and resetting the actor pool. */
#include "actors.h"
#include "paired_animation.h"
#include "action_calls.h"

extern void actor_set_input_map(Actor *a, int value);
extern void actor_clear_motion(Actor *a);
extern byte input_map_empty[];
extern short separation_pause;
extern Actor *fighter_create_from_selector(u16 kind, u16 variant, int unused, byte *base, int arg4);
extern void fighter_set_start_x(Actor *actor);
extern void animation_start_primary(short index);
extern u16 D_802ECE2A;
extern u16 field_800EED78;
extern u16 field_802909C0;
extern u16 field_802C1BF8;
extern byte *player_package;
extern int front_layer;
extern int body_height_by_kind[];
extern int texture_acquire(short width, short height);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void player_create_actor(void);
extern void actor_apply_normal_palette(void);
extern void fighter_set_checkpoint_position(Actor *);
extern void *fill_bytes_signed_count(void *dest, int value, int count);
extern void fighter_start_dispatch(void);
extern short stage_reload_pending;
extern short saved_player_health;
extern u16 player_buttons[];
extern void actor_list_insert(Actor *, Actor **);
extern void opponent_enter_mirrored(void);
extern u16 second_pad_buttons[];
extern Actor *second_fighter_actor;
extern Controller *second_fighter;
/* The duplicate inherits the original actor's inline bounds pointer.
 * Refresh +60..+9F including that pointer and both resource selectors. */
typedef struct { u32 words[16]; } EffectFrame;
#define EFFECT_FRAME(a) (*(EffectFrame *)((byte *)(a) + 0x60))
extern void actor_reset_render_words(void);
extern void actor_reset_player_words(void);
extern Actor field_8010BD20[];
extern int D_802C0CF0;
extern int D_801AF40C;
/* Alias of field_8010BD20[79].next, the terminal link. */
extern int D_80111388;
extern short field_80111EA0;
extern Actor *free_actors;
extern void controller_remove_masked(u16 type, u16 mask);
extern void install_action(Controller *p, Process entry);
extern int stage_id;
extern int wind_802F60AC;
extern void player_fall_transition(void);
extern short field_8009FC58;
extern short field_8009FC5A;
/* Keep both paths local to let GCC reuse the player pointer at the join. */
#define TRANSITION() { \
    player_actor->velocity_x = 0; \
    g_player_controller->args[6] = -1; \
    g_player_controller->saved_entry = player_fall_transition; \
    g_player_controller->airborne_ticks = 1; \
    actor_install_reaction((int)player_fall_transition, g_player_controller); \
    field_8009FC5A = 0; \
    field_8009FC58 = 0; \
    controller_exit_current(); \
}

void actor_pool_reset(void)
{
    int i;
    actor_reset_render_words();
    actor_reset_player_words();
    D_802C0CF0 = 0;
    D_801AF40C = 0;
    field_80111EA0 = 1;
    free_actors = field_8010BD20;
    for (i = 0; i < 79; i++)
        field_8010BD20[i].next = &field_8010BD20[i + 1];
    D_80111388 = 0;
    active_actors = 0;
}

void fighter_interrupt_opponent_input(Process entry)
{
    Controller *o = g_current_controller->opponent;
    if (o->type == 1) controller_remove_masked(0x300, 0xFFFF);
    else controller_remove_masked(0x301, 0xFFFF);
    install_action(o, entry);
    o->control_flags |= 4;
}

void player_create_controller(void)
{
    int texture, y;
    Controller *clone, *pc;
    u16 saved = g_current_controller->type;
    g_current_controller->type = 1;
    player_create_actor();
    g_current_controller->type = saved;
    clone = controller_clone_alloc(1, fighter_start_dispatch);
    y = *(short *)&player_actor->y;
    g_player_controller = clone;
    clone->floor_y = y;
    texture = texture_acquire(0x20, 0x40);
    g_player_controller->actor = player_actor;
    g_player_controller->companion_texture = texture;
    fill_bytes_signed_count(&g_player_controller->input, 0, 0xA0);
    g_player_controller->floor_y = 0;
    if (stage_reload_pending) {
        if (saved_player_health > 0) g_player_controller->health = saved_player_health;
        else g_player_controller->health = 1;
        stage_reload_pending = 0;
    } else {
        g_player_controller->health = 0xA6;
    }
    g_player_controller->input = player_buttons;
    actor_list_insert(player_actor, &active_actors);
    fighter_set_checkpoint_position(player_actor);
    pc = g_player_controller;
    player_actor->kind = 4;
    player_actor->velocity_x = 0;
    player_actor->saved_velocity_x = 0;
    player_actor->velocity_y = 0;
    player_actor->render |= 0x1000;
    pc->mana = 0xA6;
    pc->health = 0xA6;
    actor_apply_normal_palette();
}

void opponent_create_second_fighter(void)
{
    Controller *clone;
    int y;
    u16 saved = g_current_controller->type;
    g_current_controller->type = 2;
    opponent_enter_mirrored();
    g_current_controller->type = saved;
    clone = controller_clone_alloc(2, fighter_start_dispatch);
    y = *(short *)&second_fighter_actor->y;
    second_fighter = clone;
    clone->actor = second_fighter_actor;
    clone->floor_y = y;
    fill_bytes_signed_count(&clone->input, 0, 0xA0);
    second_fighter->health = 0xA6;
    second_fighter->floor_y = 0;
    second_fighter->input = second_pad_buttons;
    actor_list_insert(second_fighter_actor, &active_actors);
    fighter_set_checkpoint_position(second_fighter_actor);
    second_fighter_actor->kind = 0xFFFF;
}

void player_create_actor(void)
{
    Actor *actor;
    if (D_802ECE2A != field_800EED78 && (field_802909C0 != 6 || (field_802C1BF8 ^ 1) == 0))
        D_802ECE2A = field_800EED78;
    actor = fighter_create_from_selector(field_800EED78, 1, 0, player_package, 0);
    actor->texture_copy = 0x20;
    actor->tag = 1;
    actor->layer = front_layer;
    player_actor = actor;
    actor->body_height = body_height_by_kind[4];
    fighter_set_start_x(player_actor);
    g_current_controller->actor = player_actor;
    animation_start_primary(0);
}

/* Test the signed motion phase at +18, independently of the current Y. */
void watch_player_fall(void)
{
    for (;;) {
        if (stage_id == 1) {
            if ((int)player_actor->velocity_y > 0x180000 && !wind_802F60AC) {
                TRANSITION();
            }
        } else if ((int)player_actor->velocity_y > 0x180000) {
            TRANSITION();
        }
        controller_wait(2);
    }
}

void actor_restart_linked_action(u16 mode, Process entry)
{
    Controller *c;
    if (mode == 1) separation_pause = 0x40;
    actor_clear_motion(g_current_controller->opponent_actor);
    actor_set_input_map(g_current_controller->opponent_actor, (int)input_map_empty);
    c = g_current_controller;
    g_current_controller = c->opponent;
    g_current_controller->action = 0;
    g_current_controller->control_flags |= 4;
    g_current_controller = c;
    install_action(c->opponent, entry);
}

void effect_follow_owner(void)
{
    Controller *owner = (Controller *)g_current_controller->args[6];
    while (owner->args[3]) {
        EFFECT_FRAME(g_current_controller->actor) = EFFECT_FRAME(owner->actor);
        g_current_controller->actor->frame_pending = 0;
        controller_wait(4);
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
