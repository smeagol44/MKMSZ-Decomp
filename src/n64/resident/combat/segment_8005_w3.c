#include "target_access.h"
#include "floor_search.h"
/* Task 8B W3: hand reconstructions in global code 0x80050000-0x8005FFFF.
 * Names are analysis labels; field views come from actors.h. */
#include "action_calls.h"
#include "restart.h"
extern void enemy_decide(void);
extern void enemy_poll_reactions(void);
extern void animation_seek_before_terminator(void);
extern void combo_finish(void);
extern int controller_is_player(void);
extern void fighter_run_defeat(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void pickup_action(void);
extern void boss_scripted_defeat(void);
extern int field_800A141C;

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

/* Observed: process body; arg0 selects an animation (passed as a short to
 * animation_select_stream) and 0x22 disables the input checks in the second loop. */
void fighter_get_up(int arg0)
{
    u16 id;

    g_current_controller->args[7] = (u32)&field_800A141C;
    if (g_current_controller == g_player_controller && g_current_controller->health == 0) {
        g_current_controller->action = 0x509;
        action_exit(g_current_controller->actor);
    }
    id = g_current_controller->actor->kind;
    if ((id != 0x12) & (id != 0x1C) && g_current_controller->health == 0) {
        animation_select_second_phase(0x1E);
        animation_play_phase(4);
        fighter_run_defeat();
    }
    if (g_current_controller->actor->kind == 0xC)
        sfx_play_random_sound(0x14B, 2, 0, sfx_pan_from_view());
    combo_finish();
    if ((u16)controller_is_player() == 0x4000) {
        animation_select_stream(0, arg0);
        animation_rate_init(2);
        while (1) {
            if (*(int *)g_current_controller->stream == 0) {
                boss_scripted_defeat();
                controller_wait(2);
                RESUME(enemy_decide);
            }
            if (g_current_controller->actor->kind != 0x1D)
                enemy_poll_reactions();
            animation_rate_advance();
            controller_wait(1);
        }
    }
    if (*g_current_controller->input & 0x4000) {
        combo_finish();
        animation_select_stream(0, 4);
        animation_seek_before_terminator();
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->request = 0x12;
        RESUME(pickup_action);
        return;
    }
    animation_select_stream(0, arg0);
    animation_rate_init(2);
    while (1) {
        animation_rate_advance();
        if (*(int *)g_current_controller->stream == 0) {
            controller_wait(2);
            action_exit(g_current_controller->actor);
        }
        if ((u16)arg0 != 0x22) {
            if (*g_current_controller->input & 0x4000) {
                g_current_controller->request = 0x11;
                RESUME(pickup_action);
            }
            if (*g_current_controller->input & 0x1000) {
                g_current_controller->request = 0x10;
                RESUME(pickup_action);
            }
        }
        controller_wait(1);
    }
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

extern byte *grunt_shot_file, *prison_attacker_file, *prison_dropped_weapon_file, *bridge_dropped_weapon_file, *field_802E7DC4;
extern byte *field_802E823C, *field_802E83E4;
extern FloorSearchRow *scene_floors;
extern int traits_by_kind[];
extern void debris_run_piece(void);

/* The base fighter replaces the armed actor's package. The class
 * 0x207 child gets the detached part, with a separate selector for
 * kind 15. The first four paths share the last four stores. All
 * five can attempt stores through a failed pop. */
void grunt_drop_weapon(Actor *a)
{
    u16 id = a->kind;
    register Controller *child __asm__("$6");
    u32 floor;
    register u32 palette __asm__("$4");
    register u32 bias __asm__("$2");
    Controller *owner;
    register byte *resource __asm__("$2");
    byte *grunt_package;
    u32 grunt_palette;
    int y;

    if (id == 0x15) {
        a->base = grunt_shot_file;
        g_current_controller->actor->kind = 0x14;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        child = controller_clone_alloc(0x207, debris_run_piece);
        owner = g_current_controller;
        resource = prison_attacker_file;
        floor = owner->floor_y;
        palette = 0x1B7DC;
        TARGET_AT(byte *, child, 0x684) = resource;
        bias = 0xAC00;
        goto publish;
    } else if (id == 0x16) {
        a->base = grunt_shot_file;
        g_current_controller->actor->kind = 0x14;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        child = controller_clone_alloc(0x207, debris_run_piece);
        owner = g_current_controller;
        resource = prison_dropped_weapon_file;
        floor = owner->floor_y;
        palette = 0x1C418;
        TARGET_AT(byte *, child, 0x684) = resource;
        bias = 0xBE00;
        goto publish;
    } else if (id == 0x17) {
        a->base = grunt_shot_file;
        g_current_controller->actor->kind = 0x14;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        child = controller_clone_alloc(0x207, debris_run_piece);
        owner = g_current_controller;
        resource = bridge_dropped_weapon_file;
        floor = owner->floor_y;
        palette = 0x1306C;
        TARGET_AT(byte *, child, 0x684) = resource;
        bias = 0xC800;
        goto publish;
    } else if (id == 0x18) {
        a->base = grunt_shot_file;
        g_current_controller->actor->kind = 0x14;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        child = controller_clone_alloc(0x207, debris_run_piece);
        owner = g_current_controller;
        resource = field_802E823C;
        floor = owner->floor_y;
        palette = 0x19134;
        TARGET_AT(byte *, child, 0x684) = resource;
        bias = 0xB900;
publish:
        TARGET_AT(u32, child, 0x688) = palette;
        TARGET_AT(u32, child, 0x68C) = 0;
        TARGET_AT(u32, child, 0x690) = 0;
        /* Keep the floor addition after the two zero stores. */
        __asm__ __volatile__("" ::: "memory");
        floor += bias;
        TARGET_AT(u32, child, 0x680) = floor;
        a->render &= ~0x100;
        owner->trait_flags &= 1;
        owner->trait_flags |= traits_by_kind[owner->actor->kind];
    } else if (id == 0xF) {
        y = find_floor_by_span(0x30, g_current_controller->actor->x >> 8, g_current_controller->actor->y >> 8);
        y = TARGET_AT(u32, scene_floors, (u32)y * sizeof(FloorSearchRow) + 4) << 8;
        a->base = field_802E7DC4;
        g_current_controller->actor->kind = 0xE;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        child = controller_clone_alloc(0x207, debris_run_piece);
        grunt_palette = 0x1C6AC;
        grunt_package = field_802E83E4;
        TARGET_AT(u32, child, 0x680) = (u32)y + 0xAC00;
        TARGET_AT(u32, child, 0x688) = grunt_palette;
        TARGET_AT(u32, child, 0x68C) = 1;
        TARGET_AT(u32, child, 0x690) = 0;
        TARGET_AT(byte *, child, 0x684) = grunt_package;
        a->render &= ~0x100;
        g_current_controller->trait_flags &= 1;
        g_current_controller->trait_flags |= traits_by_kind[g_current_controller->actor->kind];
    }
}
