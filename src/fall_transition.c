#include "action_calls.h"
#include "stage_fall.h"
extern void controller_swap(Controller *a, Controller *b);
extern byte field_8009F988[];
extern byte field_800B12DC[];
extern byte field_800B1318[];
extern byte field_801AE580[];
extern void func_80001F8C(short priority, short b, short c, short d, u16 e, u16 f, u16 g, u16 h);
extern int func_80015FD8(int limit);
extern int func_8002FE90(Controller *c, u16 flag, short index, short count);
extern void func_80035578(void);
extern void fall_clamp_player_to_trigger(void);
extern void func_80037C80(void);
extern void func_8005EF5C(int, byte *, int, int, int, int);
extern void func_80064C18(int slot, int arg, int value);
extern void func_80081148(int);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern int stage_id;

void player_fall_transition(void)
{
    short start, frame;
    int dir, i;
    byte *effect;

    func_8002B05C(g_current_controller->actor, (int)field_8009F988);
    field_800BF308 = 1;
    func_80064C18(0xAA, 2, func_80064FA4());
    player_actor->flags |= 0x4000;
    if (stage_id == 0)
        field_801AE580[1] = 0;
    if (stage_id == 3)
        player_set_horizontal_velocity((byte *)player_actor, 0);
    /* args[6] holds the trigger index or alternate mode until effect setup
     * below, which reuses the slot for a controller address. */
    if (g_current_controller->args[6] != (u32)FALL_ALTERNATE_MODE)
        controller_clone_alloc(0x15, fall_clamp_player_to_trigger);

    if (g_current_controller->action == 0x308) {
        func_8002FE54(0, 0x2E);
        g_current_controller->stream += 8;
        func_80031070(2);
        func_8002FE54(0, 0x1E);
        g_current_controller->stream += 16;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(2);
    } else {
        start = func_8002FE90(g_player_controller, 0, 0x1E, 5);
        if (start <= 0) {
            func_8002FE54(0, 0x1E);
            g_current_controller->stream += 4;
            start = 1;
        }
        for (frame = start; frame < 5; frame++) {
            animation_advance((byte *)g_current_controller->actor);
            controller_wait(2);
        }
    }

    g_current_controller->action = 0x50A;
    func_8002FE54(1, 8);
    animation_rate_init(2);
    do {
        animation_rate_advance();
        controller_wait(1);
    } while (player_actor->y < g_current_controller->floor_y && g_current_controller->field6B2);
    player_actor->step = 0;
    actor_clear_motion(player_actor);
    player_actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : player_actor->y;
    func_80001F8C(10, 30, 30, 3, 0, 6, 5, 6);
    func_80081148(2);
    func_80064C18(16, 0, func_80064FA4());

    dir = player_actor->render & 0x10 ? 1 : -1;
    effect = g_current_controller->args[6] == (u32)FALL_ALTERNATE_MODE ? field_800B1318 : field_800B12DC;
    g_current_controller->actor = 0;
    func_8005EF5C(3, effect, player_actor->x + dir * 0x4600 + ((u32)func_80015FD8(15) << 8),
                  player_actor->y + ((u32)func_80015FD8(15) << 8), 0, 0x30);
    g_current_controller->args[6] = (u32)g_current_controller->next;
    for (i = 0; i <= 0x7800; i += 0x3C00) {
        func_8005EF5C(3, effect, player_actor->x - i * dir + ((u32)func_80015FD8(15) << 8),
                      player_actor->y + ((u32)func_80015FD8(15) << 8), 0, 0);
    }
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);

    g_current_controller->actor = (Actor *)1;
    g_current_controller->args[6] = 1;
    controller_clone_alloc(0x15, func_80037C80);
    g_current_controller->actor = player_actor;
    func_8002FE54(0, 0x1E);
    g_current_controller->stream += 28;
    animation_advance((byte *)g_current_controller->actor);
    g_current_controller->action = 0x502;
    g_current_controller->field654 = 0;
    g_current_controller->field6B2 = 0;
    g_player_controller->request = 0;
    controller_wait(120);
    func_80035578();
    for (;;)
        controller_wait(1);
}
