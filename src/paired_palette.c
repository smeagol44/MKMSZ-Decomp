#include "target_access.h"
#include "action_calls.h"
#include "palette_slots.h"
extern void animation_skip_phase(void);
extern void actor_remove_attachments(void);
extern void func_80034C8C(Actor *a, int *left, int *right);
extern void func_80044B34(int dx, int dy);
extern void func_80044BEC(void);
extern void func_80064C18(int slot, int arg, int value);
extern signed char func_80065200(int x);
extern int palette_acquire(byte *source, short count, short mode);
extern int stage_id;

void run_paired_palette_sequence(void)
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
    func_80032880(actor);
    animation_select_stream(1U, 0);
    animation_play_phase(2U);
    tick = 0;
    func_80064C18(0x1E9, 0, (int) func_80065200(g_current_controller->actor->x));
    /* The parent link is stored in the delay slot of the first wait. */
    TARGET_DELAY_SLOT_AT(u32, controller_clone_alloc(0x800, func_80044BEC), 0x680) =
        (u32)g_current_controller;
    controller_wait(2);
    saved = g_current_controller;
    g_current_controller = (other = saved->field648)->field4;
    animation_select_stream(1U, 1);
    target = saved->actor;
    g_current_controller = saved;
    target->flags |= 0x100;
    do {
        func_80044B34(0, 0);
        controller_wait(1);
        tick += 1;
    } while (tick < 8);
    if (stage_id != 4) {
        func_80034C8C(g_player_controller->actor, &left, &right);
        if (actor->x < g_player_controller->actor->x) {
            actor->x = g_player_controller->actor->x + (right < 501 ? -0xAA00 : 0xAA00);
            func_80031EF0(actor);
        } else {
            actor->x = g_player_controller->actor->x + (left >= 501 ? -0xAA00 : 0xAA00);
            func_80031EF0(actor);
        }
        first = g_current_controller;
        g_current_controller = (other = first->field648)->field4;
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
            g_current_controller = other->field4;
            animation_advance((byte *) other);
            g_current_controller = second;
            animation_advance((byte *) actor);
            controller_wait(2);
        } while (frame < 3);
    }
    actor_remove_attachments();
}
