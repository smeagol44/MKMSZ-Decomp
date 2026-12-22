/* Two attack sequences that drive a partner effect through +648.
 *
 * The clone request is not checked. Its link words are stored through a
 * possibly zero result, and the partner read after the first wait is only
 * valid if the clone published it. TARGET_RECORD names that record. See
 * docs/campaigns/omega/15/omega15.md. */
#include "target_access.h"
#include "action_calls.h"
#include "palette_slots.h"

#define PARTNER TARGET_RECORD(Actor, other)

extern int *field_800AF340[];
extern int palette_acquire(byte *source, short count, short mode);
extern int random_uniform(unsigned int n);
extern int stage_id;
extern signed char sfx_pan_at_fixed_x(int x);
extern u16 func_8002BA04(int a, u16 b);
extern void actor_remove_attachments(void);
extern void actor_step_with_partner(int dx, int dy);
extern void actor_wall_distances(Actor *a, int *left, int *right);
extern void animation_skip_phase(void);
extern void func_80044BEC(void);
extern void func_80047AD0(void);
extern void func_80047BC8(void);
extern void func_80047D20(void);
extern void sfx_play_panned(int slot, int arg, int value);

void func_80044CB4(void)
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
    TARGET_DELAY_SLOT_AT(u32, controller_clone_alloc(0x800, func_80044BEC), 0x680) =
        (u32)g_current_controller;
    controller_wait(2);
    saved = g_current_controller;
    other = saved->field648;
    g_current_controller = PARTNER->field4;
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
        other = first->field648;
        g_current_controller = PARTNER->field4;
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
                actor->field80 = field_80290A00[(short)palette].active;
            }
            if (frame == 1) {
                nextPalette = palette_acquire(actor->base + 0x4EA4C, 0x100, 0) - PALETTE_BIAS;
                actor->palette = nextPalette;
                actor->field80 = field_80290A00[(short)nextPalette].active;
                current = g_current_controller->actor;
                current->flags &= ~0x100;
            }
            second = g_current_controller;
            other = second->field648;
            frame += 1;
            g_current_controller = PARTNER->field4;
            animation_advance((byte *)other);
            g_current_controller = second;
            animation_advance((byte *)actor);
            controller_wait(2);
        } while (frame < 3);
    }
    actor_remove_attachments();
}

void func_80047E10(void)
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
            sfx_play_panned(0x1E7, 0, (int)func_80064FA4());
            controller = controller_clone_alloc(0x800, func_80047AD0);
            parent = g_current_controller;
            /* Even if the request failed, attempt X, Y and parent in order. */
            TARGET_AT(int, controller, 0x684) = dx;
            TARGET_AT(int, controller, 0x688) = dy;
            TARGET_DELAY_SLOT_AT(u32, controller, 0x680) = (u32)parent;
            controller_wait(2);
            controller = g_current_controller;
            other = controller->field648;
            g_current_controller = PARTNER->field4;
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
            if ((func_8002BA04(field_800AF340[g_current_controller->actor->field78][index], 0U) & 0xFFFF) == 0x8000) {
                g_current_controller->field648 = 0;
                install_action(PARTNER->field4, func_80047BC8);
            } else {
                actor_step_with_partner(dx, dy);
                controller_wait(2);
                if ((func_8002BA04(field_800AF340[g_current_controller->actor->field78][index + 1], 0U) & 0xFFFF) == 0x8000) {
                    g_current_controller->field648 = 0;
                    install_action(PARTNER->field4, func_80047BC8);
                } else {
                    g_current_controller->field648 = 0;
                    install_action(PARTNER->field4, func_80047D20);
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
