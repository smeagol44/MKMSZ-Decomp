#include "action_calls.h"
#include "target_access.h"

extern byte *field_801AE46C, *field_801114C0, *field_802E7268;
extern int field_8009A644[];
extern void debris_run_piece(void);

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
    owner->trait_flags |= field_8009A644[owner->actor->kind];
}
