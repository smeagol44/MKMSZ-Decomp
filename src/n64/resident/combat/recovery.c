/* Getting up, bouncing off walls and dropping weapons. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "target_access.h"
#include "floor_search.h"
#include "restart.h"
#include "actors.h"
#include "motion_status.h"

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
extern byte *grunt_shot_file;
extern byte *prison_attacker_file;
extern byte *prison_dropped_weapon_file;
extern byte *bridge_dropped_weapon_file;
extern byte *field_802E7DC4;
extern byte *field_802E823C;
extern byte *field_802E83E4;
extern FloorSearchRow *scene_floors;
extern int traits_by_kind[];
extern void debris_run_piece(void);
extern void fighter_play_landing_sound(void);
void controller_wait(int ticks);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);
extern void action_exit(Actor *);
void throw_copy_velocity_to_partner(void);
void fighter_land_knockdown(void);
#define ABS(x) ((x) < 0 ? -(x) : (x))
extern void actor_clear_motion(Actor *a);
extern int controller_opponent_side(Controller *);
extern void actor_wall_distances(Actor *, int *, int *);
extern byte *field_801AE46C;
extern byte *field_801114C0;
extern byte *field_802E7268;

int fighter_hang_or_land(Actor *a, int n)
{
    Controller *c;
    g_current_controller->airborne_ticks = 1;
    if (a->y < g_current_controller->floor_y && !g_current_controller->rope_attached) {
        n >>= 1;
        do {
            controller_wait(2);
            c = g_current_controller;
            n--;
        } while (a->y < c->floor_y && ((c->rope_attached == 0) & (n != 0)));
        if (n == 0 && a->y < c->floor_y) return 0x4000;
        c->airborne_ticks = 0;
        a->acceleration_y = 0;
        actor_clear_motion(a);
        a->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : a->y;
        return 0x8000;
    }
    g_current_controller->airborne_ticks = 0;
    a->acceleration_y = 0;
    actor_clear_motion(a);
    a->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : a->y;
    return 0x8000;
}

/* Each caller also supplies a third word, unused by this routine. */
int fighter_wall_behind(Controller *c, int limit, int arg2)
{
    int value1;
    int value2;

    actor_wall_distances(g_current_controller->actor, &value1, &value2);
    if (controller_opponent_side(c) == 0x4000) {
        value1 = value2;
    }
    g_current_controller->arg0 = 0x40000;
    if (value1 < limit) {
        return 0x8000;
    }
    return 0x4000;
}

int fighter_wall_ahead(Controller *c, int limit, int unused)
{
    int value1;
    int value2;

    actor_wall_distances(g_current_controller->actor, &value1, &value2);
    if (controller_opponent_side(c) == 0x8000) {
        value1 = value2;
    }
    g_current_controller->arg0 = 0x40000;
    if (value1 < limit) {
        return 0x8000;
    }
    return 0x4000;
}

void action_pushback_process(void)
{
    Actor *a = g_current_controller->actor;
    if (controller_motion_status(a) == MOTION_STATUS_ACTIVE) {
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(a, 0x32666, -0x5A3D7, 0x7851, 5, 30);
        fighter_land_knockdown();
    } else {
        actor_set_velocity_from_opponent(g_current_controller, a, 0x73333);
        g_current_controller->args[7] = 10;
        do {
            controller_wait(1);
            throw_copy_velocity_to_partner();
        } while (--g_current_controller->args[7]);
    }
    do {
        controller_wait(1);
        throw_copy_velocity_to_partner();
        actor_set_velocity_from_opponent(g_current_controller, a, ABS((int)a->velocity_x >> 1));
    } while (ABS((int)a->velocity_x >> 1) > 0x1000);
    throw_copy_velocity_to_partner();
    action_exit(a);
}

/* Task 8B W3: hand reconstructions in global code 0x80050000-0x8005FFFF.
 * Names are analysis labels; field views come from actors.h. */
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

void fighter_play_hit_frame_and_exit(void)
{
    animation_select_stream(0U, 0x1C);
    g_current_controller->stream += 4;
    animation_play_phase(4U);
    controller_wait(8);
    action_exit(g_current_controller->actor);
}

/* Keep the two class-0x207 payloads separate. The first store and
 * order differ even if the allocator supplies a zero base. */
void monk_drop_weapon(Actor *actor)
{
    Controller *child;
    register Controller *owner __asm__("$5");
    u32 floor2, floor5;
    register byte *base __asm__("$3");
    u16 kind = actor->kind;

    if (kind == 2) {
        actor->base = field_801AE46C;
        g_current_controller->actor->kind = 1;
        animation_select_stream(0, 0);
        actor->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        child = controller_clone_alloc(0x207, debris_run_piece);
        owner = g_current_controller;
        floor2 = owner->floor_y + 0xC300U;
        TARGET_AT(byte *, child, 0x684) = field_801AE46C;
        TARGET_AT(u32, child, 0x68C) = 1;
        TARGET_AT(u32, child, 0x688) = 0x22AD8;
        TARGET_AT(u32, child, 0x690) = 0;
        TARGET_DELAY_SLOT_AT(u32, child, 0x680) = floor2;
    } else if (kind == 5) {
        actor->base = field_801114C0;
        g_current_controller->actor->kind = 26;
        animation_select_stream(0, 0);
        actor->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        child = controller_clone_alloc(0x207, debris_run_piece);
        owner = g_current_controller;
        /* Only this branch uses a different package for the child. */
        base = field_802E7268;
        floor5 = owner->floor_y + 0xAC00U;
        TARGET_AT(u32, child, 0x688) = 0xA264;
        TARGET_AT(byte *, child, 0x684) = base;
        TARGET_AT(u32, child, 0x68C) = 0;
        TARGET_AT(u32, child, 0x690) = 0;
        TARGET_AT(u32, child, 0x680) = floor5;
    } else {
        return;
    }

    actor->render &= ~0x100;
    owner->trait_flags &= 1;
    owner->trait_flags |= traits_by_kind[owner->actor->kind];
}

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

void fighter_show_floor_impact(void)
{
    Actor *actor;

    actor = g_current_controller->actor;
    actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : actor->y;
    animation_select_second_phase(0x1E);
    animation_advance((byte *) actor);
    fighter_play_landing_sound();
}
