#include "action_calls.h"

extern void func_80028CBC(void), func_800320A4(void), func_800341AC(Actor *);
extern Controller *func_80031D00(void);
extern int func_80033BB4(Actor *, int);
extern u16 func_80033FC8(u16, u16, u16, u32, short);
extern void func_80064B98(int, unsigned int, int, int, int);

#define CHOOSE(actionId, index, count, animation) { \
    g_current_controller->action = actionId; \
    other = func_80031D00(); \
    if (other) { \
        int x = other->actor->x; \
        int player = g_player_controller->actor->x; \
        if ((x - player < 0 ? player - x : x - player) < 0x19000 || (other->field6BC & 0x200)) \
            func_80031EF0(actor); \
    } \
    func_80028CBC(); \
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78); \
    g_current_controller->field6C2 = index; \
    g_current_controller->args[2] = 4; \
    result = func_80033FC8(index, count, 3, 0x7851, animation); \
}

void func_80033914(int choice)
{
    Actor *actor = g_current_controller->actor;
    Controller *other;
    u32 step, phase;
    register u16 result __asm__("$3");

    /* All known calls choose 0 or 1. For other values the stock test
     * uses the incoming low half of v1, untouched by the entry loads. */
    __asm__("" : "=r"(result) : "r"(actor), "r"(g_current_controller));
    switch ((u16)choice) {
    case 0:
        CHOOSE(0x10C, 9, 15, 0x18);
        break;
    case 1:
        CHOOSE(0x10B, 10, 16, 0x17);
        break;
    }
    if ((u16)result == 0x8000) {
        g_current_controller->action = 0x609;
        step = actor->step;
        phase = actor->phase;
        actor->phase = 0;
        actor->step = 0;
        if ((u16)func_80033BB4(actor, 8) == 0x4000) {
            actor->step = step;
            actor->phase = phase;
            g_current_controller->field68C = 0;
            g_current_controller->stream += 4;
            actor->step = 0xD28F;
            func_800341AC(actor);
        }
    }
    func_800320A4();
    func_800328FC(actor);
}
