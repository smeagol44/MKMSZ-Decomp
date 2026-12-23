/* Six attack sequences that drive a partner effect through +648.
 *
 * The clone request is not checked. Its link words are stored through a
 * possibly zero result, and the partner read after the first wait is only
 * valid if the clone published it. TARGET_RECORD names that record. See
 * docs/campaigns/omega/15/omega15.md. */
#include "target_access.h"
#include "action_calls.h"
#include "palette_slots.h"

#define PARTNER TARGET_RECORD(Actor, other)
#define CHILD TARGET_RECORD(Controller, saved)
#define STRIKES strike_lists_by_kind[g_current_controller->actor->kind]

extern int *strike_lists_by_kind[];
extern int effect_spawn_x, effect_spawn_z, effect_spawn_y;
extern u16 strike_was_blocked;
extern int palette_acquire(byte *source, short count, short mode);
extern int random_uniform(unsigned int n);
extern int stage_id;
extern signed char sfx_pan_at_fixed_x(int x);
extern u16 strike_query(int a, u16 b);
extern void actor_remove_attachments(void);
extern void actor_step_with_partner(int dx, int dy);
extern void actor_wall_distances(Actor *a, int *left, int *right);
extern void animation_skip_phase(void);
extern void quan_chi_palette_effect(void);
extern void quan_chi_flying_effect_partner(void), quan_chi_flying_effect_leave(void), quan_chi_flying_effect_hold(void), quan_chi_flying_effect(void);
extern void quan_chi_thrown_effect_partner(void), quan_chi_thrown_effect_impact(void), quan_chi_thrown_effect_flight(void);
extern void shinnok_held_effect_4(void);
extern void shinnok_thrown_effect_impact(void);
extern void shinnok_thrown_effect_flight(void);
extern void fighter_drop_from_air_action(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void model_launch_green_quads(void), prepare_detachable_projectile(void);
extern void run_detached_projectile(void);
extern void sfx_play_panned(int slot, int arg, int value);

void quan_chi_palette_attack(void)
{
    int left;
    int right;
    Actor *current;
    Actor *actor;
    Actor *target;
    Actor *other;
    Controller *saved;
    Controller *first;
    Controller *second;
    int tick;
    int frame;
    u16 palette;
    u16 nextPalette;

    actor = g_current_controller->actor;
    action_begin(actor);
    animation_select_stream(1U, 0);
    animation_play_phase(2U);
    tick = 0;
    sfx_play_panned(0x1E9, 0, (int)sfx_pan_at_fixed_x(g_current_controller->actor->x));
    /* The parent link is stored in the delay slot of the first wait. */
    TARGET_DELAY_SLOT_AT(u32, controller_clone_alloc(0x800, quan_chi_palette_effect), 0x680) =
        (u32)g_current_controller;
    controller_wait(2);
    saved = g_current_controller;
    other = saved->attachment;
    g_current_controller = PARTNER->owner;
    animation_select_stream(1U, 1);
    target = saved->actor;
    g_current_controller = saved;
    target->flags |= 0x100;
    do {
        actor_step_with_partner(0, 0);
        controller_wait(1);
        tick += 1;
    } while (tick < 8);
    if (stage_id != 4) {
        actor_wall_distances(g_player_controller->actor, &left, &right);
        if (actor->x < g_player_controller->actor->x) {
            actor->x = g_player_controller->actor->x + (right < 501 ? -0xAA00 : 0xAA00);
            actor_face_opponent(actor);
        } else {
            actor->x = g_player_controller->actor->x + (left >= 501 ? -0xAA00 : 0xAA00);
            actor_face_opponent(actor);
        }
        first = g_current_controller;
        other = first->attachment;
        g_current_controller = PARTNER->owner;
        animation_select_second_phase(0x42);
        g_current_controller = first;
        animation_select_second_phase(0x41);
        animation_skip_phase();
        frame = 0;
        do {
            if (frame == 0) {
                /* Signed selector relative to handles + 128. Zero handle reads handles[0]. */
                register byte *base __asm__("$2") = actor->base + 0x4EBD0;
                palette = palette_acquire(base + 4, 0x100, 0) - PALETTE_BIAS;
                actor->palette = palette;
                actor->palette_active = field_80290A00[(short)palette].active;
            }
            if (frame == 1) {
                nextPalette = palette_acquire(actor->base + 0x4EA4C, 0x100, 0) - PALETTE_BIAS;
                actor->palette = nextPalette;
                actor->palette_active = field_80290A00[(short)nextPalette].active;
                current = g_current_controller->actor;
                current->flags &= ~0x100;
            }
            second = g_current_controller;
            other = second->attachment;
            frame += 1;
            g_current_controller = PARTNER->owner;
            animation_advance((byte *)other);
            g_current_controller = second;
            animation_advance((byte *)actor);
            controller_wait(2);
        } while (frame < 3);
    }
    actor_remove_attachments();
}

void quan_chi_launch_flying_effect(void)
{
    Actor *actor;
    Actor *other;
    Controller *saved;

    actor = g_current_controller->actor;
    action_begin(actor);
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 2);
    animation_advance((byte *)actor);
    saved = controller_clone_alloc(0x800, quan_chi_flying_effect_partner);
    TARGET_DELAY_SLOT_AT(u32, saved, 0x680) = (u32)g_current_controller;
    controller_wait(2);
    animation_select_stream(1, 2);
    saved = g_current_controller;
    other = saved->attachment;
    g_current_controller = PARTNER->owner;
    animation_select_stream(1, 3);
    g_current_controller = saved;
    sfx_play_panned(2, 0, sfx_pan_from_view());
    actor_step_with_partner(0, 0);
    controller_wait(4);
    actor_step_with_partner(0, 0);
    controller_wait(4);
    actor_step_with_partner(0, 0);
    controller_wait(4);
    if (actor->render & 0x10)
        effect_spawn_x = actor->x - 0x5A00;
    else
        effect_spawn_x = actor->x + 0x5A00;
    effect_spawn_y = g_current_controller->actor->y - 0x9000;
    effect_spawn_z = g_current_controller->actor->z;
    saved = controller_clone_alloc(0x100, model_launch_green_quads);
    CHILD->arg0 = effect_spawn_x;
    CHILD->arg1 = (struct Pickup *)effect_spawn_y;
    CHILD->args[0] = effect_spawn_z;
    if (strike_query(STRIKES[0x10], 0) != 0x8000 &&
        (actor_step_with_partner(0, 0), controller_wait(4),
         strike_query(STRIKES[0x11], 0) != 0x8000)) {
        actor_step_with_partner(0, 0);
        controller_wait(4);
        g_current_controller->attachment = 0;
        install_action(PARTNER->owner, quan_chi_flying_effect);
    } else {
        g_current_controller->attachment = 0;
        if (strike_was_blocked == 1)
            install_action(PARTNER->owner, quan_chi_flying_effect_leave);
        else
            install_action(PARTNER->owner, quan_chi_flying_effect_hold);
    }
    animation_advance((byte *)actor);
    controller_wait(0x3C);
    animation_select_second_phase(0x43);
    animation_play_phase(3);
}

void quan_chi_burst_attack(void)
{
    Actor *actor;
    Actor *other;
    Controller *saved;
    int tick;

    actor = g_current_controller->actor;
    action_begin(actor);
    tick = 0;
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 4);
    animation_advance((byte *)actor);
    saved = controller_clone_alloc(0x800, prepare_detachable_projectile);
    TARGET_DELAY_SLOT_AT(u32, saved, 0x680) = (u32)g_current_controller;
    controller_wait(2);
    animation_select_stream(1, 4);
    saved = g_current_controller;
    other = saved->attachment;
    g_current_controller = PARTNER->owner;
    animation_select_stream(1, 5);
    g_current_controller = saved;
    do {
        actor_step_with_partner(0, 0);
        controller_wait(4);
        if (!(tick++ & 1))
            sfx_play_panned(0x13, 0, sfx_pan_from_view());
    } while (tick < 7);
    if (actor->render & 0x10)
        effect_spawn_x = actor->x - 0x5000;
    else
        effect_spawn_x = actor->x + 0x5000;
    effect_spawn_y = g_current_controller->actor->y - 0x8000;
    effect_spawn_z = g_current_controller->actor->z;
    saved = controller_clone_alloc(0x100, model_launch_green_quads);
    CHILD->arg0 = effect_spawn_x;
    CHILD->arg1 = (struct Pickup *)effect_spawn_y;
    CHILD->args[0] = effect_spawn_z;
    g_current_controller->attachment = 0;
    install_action(PARTNER->owner, run_detached_projectile);
    controller_wait(0x3C);
    animation_select_second_phase(0x45);
    animation_play_phase(3);
}

/* The caller passes a value. This body never reads it. */
void quan_chi_throw_effect_airborne(int ticks)
{
    Actor *actor;
    Actor *other;
    Actor *current;
    Controller *saved, *parent;

    actor = g_current_controller->actor;
    action_begin_special(actor);
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 9);
    animation_advance((byte *)actor);
    controller_wait(3);
    animation_advance((byte *)actor);
    controller_wait(3);
    animation_advance((byte *)actor);
    controller_wait(3);
    animation_advance((byte *)actor);
    sfx_play_panned(0x1C3, 0, sfx_pan_from_view());
    saved = controller_clone_alloc(0x800, quan_chi_thrown_effect_partner);
    parent = g_current_controller;
    TARGET_AT(int, saved, 0x684) = 0x6E00;
    TARGET_DELAY_SLOT_AT(u32, saved, 0x680) = (u32)parent;
    controller_wait(2);
    current = g_current_controller->actor;
    if (current->render & 0x10)
        effect_spawn_x = current->x - 0x9600;
    else
        effect_spawn_x = current->x + 0x9600;
    effect_spawn_y = g_current_controller->actor->y - 0xC000;
    effect_spawn_z = g_current_controller->actor->z;
    saved = controller_clone_alloc(0x100, model_launch_green_quads);
    CHILD->arg0 = effect_spawn_x;
    CHILD->arg1 = (struct Pickup *)effect_spawn_y;
    CHILD->args[0] = effect_spawn_z;
    saved = g_current_controller;
    other = saved->attachment;
    g_current_controller = PARTNER->owner;
    animation_select_stream(1, 10);
    g_current_controller = saved;
    actor_step_with_partner(0x6E00, 0);
    controller_wait(3);
    actor_step_with_partner(0x6E00, 0);
    controller_wait(3);
    if (strike_query(STRIKES[27], 0) != 0x8000 &&
        (actor_step_with_partner(0x6E00, 0), controller_wait(3),
         strike_query(STRIKES[28], 0) != 0x8000)) {
        g_current_controller->attachment = 0;
        install_action(PARTNER->owner, quan_chi_thrown_effect_flight);
    } else {
        g_current_controller->attachment = 0;
        install_action(PARTNER->owner, quan_chi_thrown_effect_impact);
    }
    controller_wait(0x3C);
    fighter_drop_from_air_action();
}

void quan_chi_throw_effect(void)
{
    Actor *actor;
    Actor *other;
    Actor *current;
    Controller *saved, *parent;

    actor = g_current_controller->actor;
    action_begin(actor);
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(1, 11);
    animation_advance((byte *)actor);
    controller_wait(3);
    animation_advance((byte *)actor);
    controller_wait(3);
    animation_advance((byte *)actor);
    controller_wait(3);
    animation_advance((byte *)actor);
    sfx_play_panned(0x1C3, 0, sfx_pan_from_view());
    saved = controller_clone_alloc(0x800, quan_chi_thrown_effect_partner);
    parent = g_current_controller;
    TARGET_AT(int, saved, 0x684) = 0;
    TARGET_DELAY_SLOT_AT(u32, saved, 0x680) = (u32)parent;
    controller_wait(2);
    current = g_current_controller->actor;
    if (current->render & 0x10)
        effect_spawn_x = current->x - 0x2800;
    else
        effect_spawn_x = current->x + 0x2800;
    effect_spawn_y = g_current_controller->actor->y - 0xB800;
    effect_spawn_z = g_current_controller->actor->z;
    saved = controller_clone_alloc(0x100, model_launch_green_quads);
    CHILD->arg0 = effect_spawn_x;
    CHILD->arg1 = (struct Pickup *)effect_spawn_y;
    CHILD->args[0] = effect_spawn_z;
    saved = g_current_controller;
    other = saved->attachment;
    g_current_controller = PARTNER->owner;
    animation_select_stream(1, 10);
    g_current_controller = saved;
    actor_step_with_partner(0, 0);
    controller_wait(3);
    actor_step_with_partner(0, 0);
    controller_wait(3);
    if (strike_query(STRIKES[24], 0) != 0x8000 &&
        (actor_step_with_partner(0, 0), controller_wait(3),
         strike_query(STRIKES[25], 0) != 0x8000)) {
        g_current_controller->attachment = 0;
        install_action(PARTNER->owner, quan_chi_thrown_effect_flight);
    } else {
        g_current_controller->attachment = 0;
        install_action(PARTNER->owner, quan_chi_thrown_effect_impact);
    }
    controller_wait(0x32);
    animation_select_second_phase(0x4C);
    animation_play_phase(4);
}

void shinnok_three_phase_throw(void)
{
    Actor *other;
    Actor *actor;
    Controller *parent;
    Controller *controller;
    int skipFirst;
    int tick;
    int phase;
    int dy;
    int dx;
    int index;

    actor = g_current_controller->actor;
    tick = 0;
    actor_clear_motion(actor);
    g_current_controller->action = 0x21;
    skipFirst = random_uniform(0x3E8U) < 0x1F4U;
    animation_select_stream(1U, 3);
    do {
        animation_advance((byte *)actor);
        controller_wait(3);
        tick += 1;
    } while (tick < 3);
    animation_advance((byte *)actor);
    phase = 0;
    do {
        if (phase == 0) {
            dx = 0x3200;
            dy = 0x9000;
            index = 0x11;
        }
        if (phase == 1) {
            dx = 0x5000;
            dy = 0x6400;
            index = 0x13;
        }
        if (phase == 2) {
            dx = 0x5A00;
            dy = 0x3A00;
            index = 0x15;
        }
        if (((phase == 0) & (skipFirst == 1)) || ((phase == 2) & (skipFirst == 0))) {
            animation_advance((byte *)actor);
            controller_wait(3);
        } else {
            tick = 0;
            sfx_play_panned(0x1E7, 0, (int)sfx_pan_from_view());
            controller = controller_clone_alloc(0x800, shinnok_held_effect_4);
            parent = g_current_controller;
            /* Even if the request failed, attempt X, Y and parent in order. */
            TARGET_AT(int, controller, 0x684) = dx;
            TARGET_AT(int, controller, 0x688) = dy;
            TARGET_DELAY_SLOT_AT(u32, controller, 0x680) = (u32)parent;
            controller_wait(2);
            controller = g_current_controller;
            other = controller->attachment;
            g_current_controller = PARTNER->owner;
            animation_select_stream(1U, 4);
            g_current_controller = controller;
            do {
                actor_step_with_partner(dx, dy);
                controller_wait(1);
                tick += 1;
            } while (tick < 3);
            actor_step_with_partner(dx, dy);
            controller_wait(2);
            actor_step_with_partner(dx, dy);
            controller_wait(2);
            if ((strike_query(strike_lists_by_kind[g_current_controller->actor->kind][index], 0U) & 0xFFFF) == 0x8000) {
                g_current_controller->attachment = 0;
                install_action(PARTNER->owner, shinnok_thrown_effect_impact);
            } else {
                actor_step_with_partner(dx, dy);
                controller_wait(2);
                if ((strike_query(strike_lists_by_kind[g_current_controller->actor->kind][index + 1], 0U) & 0xFFFF) == 0x8000) {
                    g_current_controller->attachment = 0;
                    install_action(PARTNER->owner, shinnok_thrown_effect_impact);
                } else {
                    g_current_controller->attachment = 0;
                    install_action(PARTNER->owner, shinnok_thrown_effect_flight);
                }
            }
        }
        controller_wait(4);
        phase += 1;
        animation_skip_phase();
        animation_advance((byte *)actor);
    } while (phase < 3);
    g_current_controller->action = 0;
    controller_wait(2);
    animation_select_second_phase(0x44);
    animation_skip_phase();
    animation_skip_phase();
    animation_play_phase(4U);
    animation_select_stream(0U, 0);
}
