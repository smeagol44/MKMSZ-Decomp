/* Slides and the scripted uppercut. */
#include "action_calls.h"
#include "paired_animation.h"
#include "target_access.h"
#include "floor_search.h"
#include "restart.h"
#include "actors.h"

extern void special_restart_by_index(int);
extern byte input_map_empty[];
extern void player_uppercut(void);
extern int front_layer;
extern signed char sfx_pan_at_fixed_x(int);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern byte *pickup_resources;
extern int stage_id;
extern int texture_acquire(short, short);
extern void texture_release(int);
extern byte *field_801AE714;
extern Actor *uppercut_prop_actor;
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern int strike_query(int, int);
extern void animation_step_secondary_at_word(u16 words, short index);
extern void special_slide_recover(Actor *actor);
extern byte *strike_lists_by_kind[];
extern u16 strike_was_blocked;
extern int controller_test_back_input(Controller *);
void actor_release_attachment(Controller *c);
extern u16 input_buttons_equal(Actor *, int, int);
extern void input_install_owner_action(int, int);
extern int evaluate_power_tier(int);
extern void special_slide_entry(void);
extern short special_lock;
extern int player_experience;
extern int game_clock;
extern int field_802E7230;
extern Controller *controller_find_masked(u16 type, u16 mask);
extern short scripted_uppercut_state;
extern Controller *field_802909E0;
#define ABSD(a, b) (((a) - (b)) < 0 ? ((b) - (a)) : ((a) - (b)))
extern void D_8005A5C0(void);

void special_try_slide(void)
{
    u16 action;
    if (controller_test_back_input(g_current_controller) == 0x4000) return;
    if (evaluate_power_tier(player_experience) < 2) return;
    if (input_buttons_equal(g_current_controller->actor, 200, 200) == 0x4000) return;
    action = g_player_controller->action;
    if (action == 0x210) return;
    if (!g_player_controller->health) return;
    if (action == 0x1E) return;
    if (action == 0x1F) return;
    if (action == 0x30F) return;
    if (special_lock == 1) return;
    if (game_clock - field_802E7230 < 0x40) return;
    actor_release_attachment(g_current_controller);
    input_install_owner_action(0, (int)special_slide_entry);
}

void special_try_super_slide(void)
{
    u16 action;

    if (controller_test_back_input(g_current_controller) == 0x4000)
        return;
    if (evaluate_power_tier(player_experience) < 7)
        return;
    if (input_buttons_equal(g_current_controller->actor, 0x98, 0x98) == 0x4000)
        return;
    action = g_player_controller->action;
    if (action == 0x215) return;
    if (action == 0x1E) return;
    if (action == 0x1F) return;
    if (action == 0x30F) return;
    if (special_lock == 1)
        return;
    if (game_clock - field_802E7230 < 0x40)
        return;
    if (g_player_controller->mana < 0x60)
        return;
    actor_release_attachment(g_current_controller);
    input_install_owner_action(0, D_8005A5C0);
}

void special_slide_entry(void)
{
    special_lock = 1;
    gameplay_sfx_wrapper(0x1F, 0, (int) sfx_pan_from_view());
    special_restart_by_index(0x10);
}

void special_uppercut_entry(void)
{
    actor_set_input_map(g_current_controller->actor, (int) input_map_empty);
    player_uppercut();
    action_exit(player_actor);
}

int special_can_scripted_uppercut(void)
{
    short i;
    Actor *found = 0;
    Controller *c;
    Actor *a;

    if (scripted_uppercut_state == 2) {
        for (i = 0; i < 4; i++) {
            c = controller_find_masked(i + 2, 0xFFFF);
            if (c) {
                a = c->actor;
                if (a->kind == 0x12 || a->kind == 0x1C) {
                    found = a;
                    break;
                }
            }
        }
        if (found && (found->render & 0x10) != (player_actor->render & 0x10)
            && ABSD(found->x, player_actor->x) > 0x8CFF
            && ABSD(found->x, player_actor->x) <= 0xA400
            && found->y == player_actor->y) {
            field_802909E0 = c;
            return 0x8000;
        }
    }
    return 0x4000;
}

/* Observed: acquires a palette/texture pair (pickup_resources on stage 0,
 * field_801AE714 otherwise), spawns the actor kept in uppercut_prop_actor, waits for
 * its flag 0x20 and animation, then moves it until y reaches a stage-dependent
 * limit (speed adjusted by +-0x4E20 near the end), plays sound 0x36, waits until
 * uppercut_prop_actor is cleared and releases everything.  The palette offset is
 * assigned to a local inside the argument (keeps the constant in its own pseudo
 * before the base load); stream offsets go through a local as well. */
void player_scripted_uppercut_effects(void)
{
    int pal, palette, texture, limit, offset, phase;
    u32 speed;
    int render;
    byte *base;

    uppercut_prop_actor = 0;
    if (stage_id == 0) {
        palette = palette_acquire(pickup_resources + (pal = 0x8E18), 0x100, 0);
        if (palette < 0)
            controller_exit_current();
        texture = texture_acquire(0x41, 0x44);
        if (texture < 0) {
            palette_release(palette);
            controller_exit_current();
        }
        base = pickup_resources;
        uppercut_prop_actor = actor_from_selector((u32 *)(base + 0x20), 0, base, 1);
        offset = *(int *)(base + 0x20);
        g_current_controller->stream = pickup_resources + offset;
    } else {
        palette = palette_acquire(field_801AE714 + (pal = 0x372FC), 0x100, 0);
        if (palette < 0)
            controller_exit_current();
        texture = texture_acquire(0x3C, 0x44);
        if (texture < 0) {
            palette_release(palette);
            controller_exit_current();
        }
        base = field_801AE714;
        uppercut_prop_actor = actor_from_selector((u32 *)(base + 0x124), 0, base, 1);
        offset = *(int *)(base + 0x124);
        g_current_controller->stream = field_801AE714 + offset;
    }
    uppercut_prop_actor->palette = palette - 0x80;
    uppercut_prop_actor->texture_copy = texture;
    uppercut_prop_actor->x = 0;
    uppercut_prop_actor->y = 0;
    uppercut_prop_actor->layer = front_layer + 1;
    uppercut_prop_actor->body_height = 0x6C;
    render = player_actor->render & 0x10;
    uppercut_prop_actor->flags = 0x22;
    uppercut_prop_actor->render = render | 0x1040;
    actor_list_insert(uppercut_prop_actor, &active_actors);
    animation_advance((byte *)uppercut_prop_actor);
    while (!(uppercut_prop_actor->flags & 0x20))
        controller_wait(2);
    animation_rate_init(2);
    while (uppercut_prop_actor->acceleration_y == 0) {
        animation_rate_advance();
        controller_wait(2);
    }
    if (stage_id == 0) {
        offset = *(int *)(pickup_resources + 0x24);
        g_current_controller->stream = pickup_resources + offset;
        limit = 0x86470;
    } else {
        offset = *(int *)(field_801AE714 + 0x128);
        g_current_controller->stream = field_801AE714 + offset;
        limit = -0xEDE90;
    }
    animation_rate_init(4);
    uppercut_prop_actor->velocity_x = 0;
    if (uppercut_prop_actor->y < limit) do {
        if (limit - 0x9C40 < uppercut_prop_actor->y) {
            uppercut_prop_actor->layer = 0;
            speed = uppercut_prop_actor->velocity_x;
            uppercut_prop_actor->velocity_x = (uppercut_prop_actor->render & 0x10) ? speed + 0x4E20 : speed - 0x4E20;
        }
        phase = uppercut_prop_actor->velocity_y + uppercut_prop_actor->acceleration_y;
        uppercut_prop_actor->velocity_y = phase;
        if (limit < uppercut_prop_actor->y + ((phase >> 7) + (phase >> 8)))
            uppercut_prop_actor->y = limit;
        animation_rate_advance();
        controller_wait(2);
    } while (uppercut_prop_actor->y < limit);
    gameplay_sfx_wrapper(0x36, 0, sfx_pan_at_fixed_x(uppercut_prop_actor->x));
    uppercut_prop_actor->velocity_x = 0;
    uppercut_prop_actor->velocity_y = 0;
    uppercut_prop_actor->acceleration_y = 0;
    if (uppercut_prop_actor) do {
        controller_wait(2);
    } while (uppercut_prop_actor);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release((short)g_current_controller->actor->texture_copy);
    palette_release(g_current_controller->actor->palette + 0x80);
    controller_exit_current();
}

void special_slide(void)
{
    Actor *a = g_current_controller->actor;
    g_current_controller->action = 0x210;
    action_begin(a);
    if (g_current_controller->actor->render & 0x10)
        player_set_horizontal_velocity((byte *)g_current_controller->actor, -0xACCCC);
    else
        player_set_horizontal_velocity((byte *)g_current_controller->actor, 0xACCCC);
    animation_select_stream(1, 2);
    animation_rate_init(2);
    g_current_controller->args[6] = 28;
    do {
        controller_wait(1);
        animation_rate_advance();
        if (g_current_controller->args[6] < 21 &&
            (strike_query(*(int *)(strike_lists_by_kind[a->kind] + 0x40), 0) & 0xFFFF) == 0x8000) {
            if (strike_was_blocked) break;
            animation_step_secondary_at_word(2, 2);
            player_set_horizontal_velocity((byte *)a, (int)a->velocity_x >> 1);
            controller_wait(3);
            actor_clear_motion(a);
            controller_wait(16);
            special_slide_recover(a);
        }
    } while (--g_current_controller->args[6] && a->velocity_x);
    actor_clear_motion(a);
    a->flags = (a->flags & ~8) | 4;
    g_current_controller->action = 0x613;
    controller_wait(22);
    special_slide_recover(a);
}
