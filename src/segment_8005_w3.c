/* Task 8B W3: hand reconstructions in global code 0x80050000-0x8005FFFF.
 * Names are analysis labels; field views come from actors.h. */
#include "action_calls.h"
#include "restart.h"
extern void func_80003B54(void);
extern void func_80008B48(void);
extern void func_8003044C(void);
extern void func_80032D28(void);
extern int func_80055FBC(void);
extern void func_80056D50(void);
extern void func_80064D08(int, int, int, signed char);
extern void pickup_action(void);
extern void func_80056A8C(void);
extern int field_800A141C;

/* Observed: process body; arg0 selects an animation (passed as a short to
 * func_8002FE54) and 0x22 disables the input checks in the second loop. */
void func_80054218(int arg0)
{
    u16 id;

    g_current_controller->args[7] = (u32)&field_800A141C;
    if (g_current_controller == g_player_controller && g_current_controller->field654 == 0) {
        g_current_controller->action = 0x509;
        func_800328FC(g_current_controller->actor);
    }
    id = g_current_controller->actor->field78;
    if ((id != 0x12) & (id != 0x1C) && g_current_controller->field654 == 0) {
        func_80030378(0x1E);
        func_80031070(4);
        func_80056D50();
    }
    if (g_current_controller->actor->field78 == 0xC)
        func_80064D08(0x14B, 2, 0, func_80064FA4());
    func_80032D28();
    if ((u16)func_80055FBC() == 0x4000) {
        func_8002FE54(0, arg0);
        animation_rate_init(2);
        while (1) {
            if (*(int *)g_current_controller->stream == 0) {
                func_80056A8C();
                controller_wait(2);
                RESUME(func_80003B54);
            }
            if (g_current_controller->actor->field78 != 0x1D)
                func_80008B48();
            animation_rate_advance();
            controller_wait(1);
        }
    }
    if (*g_current_controller->input & 0x4000) {
        func_80032D28();
        func_8002FE54(0, 4);
        func_8003044C();
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->request = 0x12;
        RESUME(pickup_action);
        return;
    }
    func_8002FE54(0, arg0);
    animation_rate_init(2);
    while (1) {
        animation_rate_advance();
        if (*(int *)g_current_controller->stream == 0) {
            controller_wait(2);
            func_800328FC(g_current_controller->actor);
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

/* View of the Controller words at 0x680-0x693 (actors.h keeps 0x688-0x693 as padding). */
typedef struct {
    byte pad[0x680];
    u32 field680;
    void *field684;
    int field688, field68C, field690;
} ControllerView680;
extern byte *field_80111528, *field_80112008, *field_802C0FA0, *field_80111ED0, *field_802E7DC4;
extern byte *field_802E823C, *field_802E83E4;
extern byte *field_800C2568;
extern int field_8009A644[];
extern int func_8004B71C(int, int, int);
extern void func_8005E1FC(void);

/* Observed: chooses a new animation base by a->field78 (0x15-0x18 and 0xF),
 * clones a 0x207 process running func_8005E1FC and seeds its words 0x680-0x690.
 * The four similar cases are written out in full; GCC cross-jumps their tails. */
void func_80057478(Actor *a)
{
    u16 id = a->field78;
    ControllerView680 *c;
    int y;

    if (id == 0x15) {
        a->base = field_80111528;
        g_current_controller->actor->field78 = 0x14;
        func_8002FE54(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = g_current_controller->floor_y + 0xAC00;
        c->field684 = field_80112008;
        c->field688 = 0x1B7DC;
        c->field68C = 0;
        c->field690 = 0;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    } else if (id == 0x16) {
        a->base = field_80111528;
        g_current_controller->actor->field78 = 0x14;
        func_8002FE54(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = g_current_controller->floor_y + 0xBE00;
        c->field684 = field_802C0FA0;
        c->field688 = 0x1C418;
        c->field68C = 0;
        c->field690 = 0;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    } else if (id == 0x17) {
        a->base = field_80111528;
        g_current_controller->actor->field78 = 0x14;
        func_8002FE54(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = g_current_controller->floor_y + 0xC800;
        c->field684 = field_80111ED0;
        c->field688 = 0x1306C;
        c->field68C = 0;
        c->field690 = 0;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    } else if (id == 0x18) {
        a->base = field_80111528;
        g_current_controller->actor->field78 = 0x14;
        func_8002FE54(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = g_current_controller->floor_y + 0xB900;
        c->field684 = field_802E823C;
        c->field688 = 0x19134;
        c->field68C = 0;
        c->field690 = 0;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    } else if (id == 0xF) {
        y = func_8004B71C(0x30, g_current_controller->actor->x >> 8, g_current_controller->actor->y >> 8);
        y = *(int *)(field_800C2568 + y * 0xB8 + 4) << 8;
        a->base = field_802E7DC4;
        g_current_controller->actor->field78 = 0xE;
        func_8002FE54(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = y + 0xAC00;
        c->field688 = 0x1C6AC;
        c->field68C = 1;
        c->field690 = 0;
        c->field684 = field_802E83E4;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    }
}
