#include "input_history.h"
#include "action_calls.h"

extern Actor *actor_802E83DC;
extern Controller *field_802ECD90;
extern int field_800EEC1C, field_80291C08, field_802E7DFC;
extern volatile u32 field_802C0CE8;
extern short field_802C100A;
extern u16 field_801AF410;
extern u16 *field_8009AF94[], *field_8009AF98[];
extern u32 field_800A09C4[], field_800A0CC4[];
extern void input_append_history(int, u32 *);
extern void pickup_action(void);

void input_handle_button_event(u16 id, void *history, u16 side, u16 mode)
{
    byte unused[0x10];  /* Saved s0 is at sp + 0x20. */
    Controller *c;
    Controller *source;
    register Controller *other __asm__("$3");
    u16 *input;
    register Actor *actor __asm__("$2");
    register u16 *requests __asm__("$4");
    u16 request;
    u32 handlers;
    Process handler;

    if (!side) {
        input_require_active_side((u16)field_802C100A, 0, mode, id);
    } else {
        input_require_active_side(field_801AF410, 1, mode, id);
    }
    input_append_history(id, history);

    c = g_current_controller;
    c->arg0 = id;
    c->args[0] = side;
    if (!side) {
        if (!g_player_controller || !player_actor)
            controller_exit_current();
        actor = actor_802E83DC;
        c->opponent_actor = actor;
        other = field_802ECD90;
        c->opponent = other;
        source = g_player_controller;
        actor = player_actor;
    } else {
        actor = player_actor;
        c->opponent_actor = actor;
        other = g_player_controller;
        c->opponent = other;
        source = field_802ECD90;
        actor = actor_802E83DC;
    }
    c->field68C = source;
    input = source->input;
    c->actor = actor;
    c->input = input;
    __asm__ __volatile__("" ::: "memory");

    /* Here c changes from the history process to the selected side. */
    if (mode == 1) {
        if (field_800EEC1C)
            goto finish;
        if (!side) {
            requests = (u16 *)field_802E7DFC;
            c = g_player_controller;
        } else {
            requests = (u16 *)field_80291C08;
            c = field_802ECD90;
        }
        request = requests[id];
        if (request && c->action != 0x502 && !(*c->input & 2)) {
            c->request = request;
            install_action(c, pickup_action);
        }
        if (!side) {
            register u16 *stamp __asm__("$4");
            field_8009AF94[id * 2][0] = field_802C0CE8;
            stamp = field_8009AF98[id * 2];
            *stamp = field_802C0CE8;
        } else {
            field_8009AF94[id * 2][1] = field_802C0CE8;
            field_8009AF98[id * 2][1] = field_802C0CE8;
        }
    }
    if (!field_800EEC1C && !field_800BF308 && c->action != 0x502) {
        if (mode == 1)
            handlers = field_800A09C4[id];
        else
            handlers = field_800A0CC4[id];
        handler = *(Process *)(handlers + g_current_controller->actor->kind * 4);
        if (handler)
            handler();
    }
finish:
    controller_exit_current();
}
