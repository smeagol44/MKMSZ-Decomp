#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"
extern int actor_bottom_fixed(Actor *a);
extern int actor_top_fixed(Actor *a);
extern byte field_8009F988[];
extern int func_8002E1FC(Controller *c, u16 *damage);
extern void func_80051280(void);
extern void func_80051450(void);
extern void func_800604CC(void);
extern void func_80064C18(int slot, int arg, int value);
extern void func_80064D78(int slot);
extern int func_80064E90(int slot);
extern short field_802F10D0[];
extern byte field_800C2458[];
extern Trigger *field_802E729C;
#define INDEX field_802F10D0[i]
#define REC field_802E729C[INDEX]

#define REACT(target) \
    if ((left + 0x18) < REC.x) { \
        player_actor->render &= 0xFFEF; \
        func_8002E1FC(g_player_controller, &damage); \
        func_8002B05C(g_player_controller->actor, (int) field_8009F988); \
        func_8002E078((int)target, g_player_controller); \
    } else { \
        player_actor->render |= 0x10; \
        func_8002E1FC(g_player_controller, &damage); \
        func_8002B05C(g_player_controller->actor, (int) field_8009F988); \
        func_8002E078((int)target, g_player_controller); \
    }

void func_802EEF98(void)
{
    /* Repeated stack reads appear in all seven iterations. */
    volatile int left, right, top, bottom, x1, x2, y1, y2, i, distance, nearest;
    int unused; /* Preserve the gap before the message. */
    StageSound sound;
    u16 damage = 12;

    for (;;) {
        left = player_actor->x - 0x1800;
        right = player_actor->x + 0x1800;
        top = actor_top_fixed(player_actor) - (player_actor->fieldD8 << 9);
        bottom = actor_bottom_fixed(player_actor) - (player_actor->fieldD8 << 9);
        left >>= 8;
        right >>= 8;
        top >>= 8;
        bottom >>= 8;
        nearest = 28000;
        for (i = 0; i < 7; i++) {
            field_800C2458[INDEX] = 1;
            x1 = REC.x - 42;
            x2 = REC.x + 42;
            y1 = REC.y - 42;
            y2 = REC.y;
            distance = (x1 - left < 0) ? left - x1 : x1 - left;
            if (distance < nearest) nearest = distance;
            if ((right >= x1) && (left <= x2) && (bottom >= y1) && (top <= y2) && (g_player_controller->field654 != 0)) {
                field_800C2458[INDEX] = 0;
                if (((bottom >= y2) && (top <= y1)) || (top > y2)) {
                    REACT(func_80051280);
                } else {
                    REACT(func_80051450);
                }
                func_80064C18(0x146, 0, 0x40);
                g_current_controller->args[3] = 8;
                g_current_controller->args[2] = 0;
                g_current_controller->arg0 = (u32)x1 << 8;
                g_current_controller->records = (struct Pickup *) ((u32)x2 << 8);
                g_current_controller->args[0] = ((u32)y1 << 8) + 0xD800;
                g_current_controller->args[1] = ((u32)y2 << 8) + 0xD800;
                controller_clone_alloc(0x35, func_800604CC)->actor = player_actor;
                controller_wait(0x3C);
            }
        }
        nearest >>= 4;
        if (nearest >= 128) nearest = 127;
        nearest = 127 - nearest;
        if (nearest > 0) {
            if (func_80064E90(0x17A) != 3)
                func_80064EC8(0x17A, 0x11, 0, &sound.params);
            sound.params.field4 = nearest;
            func_80080D40(0x11, &sound);
        } else if (func_80064E90(0x17A) == 3) {
            func_80064D78(0x17A);
        }
        controller_wait(2);
    }
}
