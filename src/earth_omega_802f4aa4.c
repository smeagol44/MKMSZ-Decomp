#include "action_calls.h"

typedef struct {
    int x, y;
    byte pad8[8];
    short left;
    byte pad12[6];
    short right;
    byte pad1A[0x9E];
} Room;
/* Extend the window through the paired camera words at 80111E44/48. */
typedef struct {
    int field0, field4, field8, fieldC, field10, field14, field18, field1C;
    int field20, field24;
    byte pad28[0x14];
    int x, y;
} Window;
extern Window trigger_window;
extern Room *field_800C2568;
extern int field_8009A8E4, field_802F5E2C, D_802F5E30, D_802F5E34;
extern short field_8009FBE8, D_802F597C[];
extern byte field_8009F988[], field_801AE580[], field_802F5E20[];
struct Img;
extern void func_80038048(struct Img **);
extern void func_8001BC4C(byte *), func_80037CA0(void);
extern void func_80064C18(int, int, int);
extern signed char func_800650EC(int);
extern int func_802F49D4(void);
extern void func_802F3C74(void), func_802F4010(void), func_802F42A0(void), func_802F4478(void);

#define SHAKE() \
    g_current_controller->args[6] = 3; \
    g_current_controller->args[7] = 1; \
    controller_clone_alloc(0x15, func_80037CA0)
#define ROOM field_800C2568[id]
#define X (player_actor->x >> 8)
#define ABS(d) ((d) < 0 ? -(d) : (d))
#define WAIT_FOR_ACTION() \
    while (D_802F5E30) \
        controller_wait(1)

void func_802F4AA4(void)
{
    /* Earth texture group 1 passes exactly six frames. */
    struct Img *frames[6];
    int id, i, left, right;

    func_80038048(frames);
    func_8001BC4C((byte *)frames[0]);
    for (;;) {
        while (!*(short *)field_802F5E20 || !(id = func_802F49D4()) ||
               controller_find_masked(2, 0xFFFF))
            controller_wait(1);
        SHAKE();
        func_80064C18(0xA5, 0, func_800650EC(ROOM.x));
        controller_wait(60);
        if ((i = func_802F49D4()) != 0)
            id = i;
        func_80064C18(0xA6, 0, func_800650EC(ROOM.x));
        for (i = 1; i < 5; i++) {
            func_8001BC4C((byte *)frames[i]);
            controller_wait(10);
        }
        func_8001BC4C((byte *)frames[5]);
        if (g_player_controller->action == 0x502)
            func_80028564();
        for (i = 0; D_802F597C[i]; i++)
            field_801AE580[D_802F597C[i]] = 0;
        field_802F5E2C = 0;
        for (i = 0; i < 240 || field_802F5E2C; i++) {
            if (g_player_controller->action == 0x502)
                func_80028564();
            if (controller_find_masked(2, 0xFFFF))
                break;
            id = func_802F49D4();
            if (id) {
                left = ROOM.x + ROOM.left;
                right = ROOM.x + ROOM.right;
                if (ROOM.y < (player_actor->y >> 8) &&
                    ((ROOM.y < (player_actor->field3C >> 8) && X > left - 10 && X < right + 10) ||
                     (X > left && X < right))) {
                    if ((actor_left_fixed(player_actor) >> 8) < left) {
                        if ((int)player_actor->field14 <= 0x2ECC0)
                            player_actor->field14 = 0x2ECC0;
                    } else if ((actor_right_fixed(player_actor) >> 8) > right) {
                        if ((int)player_actor->field14 >= -0x2ECC0)
                            player_actor->field14 = -0x2ECC0;
                    } else {
                        player_actor->field14 = 0;
                    }
                    trigger_window.field1C = 1;
                    field_8009FBE8 = 1;
                    trigger_window.y = trigger_window.field14 = trigger_window.field18 = ROOM.y * 256 - field_8009A8E4;
                    D_802F5E30 = (left + right) * 128;
                    D_802F5E34 = ROOM.y * 256;
                    func_8002B05C(player_actor, (int)field_8009F988);
                    field_800BF308 = 1;
                    if ((id == 30) | (id == 51)) {
                        install_action(g_player_controller, func_802F3C74);
                        WAIT_FOR_ACTION();
                        i = 240;
                    } else if (id == 45 || id == 46) {
                        install_action(g_player_controller, func_802F4010);
                        WAIT_FOR_ACTION();
                        controller_wait(30);
                        i = 240;
                    } else if (id == 24) {
                        install_action(g_player_controller, func_802F42A0);
                        WAIT_FOR_ACTION();
                        controller_wait(30);
                        i = 240;
                    } else {
                        install_action(g_player_controller, func_802F4478);
                        func_80028564();
                    }
                }
            }
            controller_wait(1);
        }
        if (ABS(X - field_800C2568[30].x) < 210) {
            SHAKE();
            func_80064C18(0xA6, 0, func_800650EC(field_800C2568[30].x));
        } else if ((id = func_802F49D4()) != 0) {
            SHAKE();
            func_80064C18(0xA6, 0, func_800650EC(ROOM.x));
        }
        for (i = 0; D_802F597C[i]; i++)
            field_801AE580[D_802F597C[i]] = 1;
        for (i = 5; i >= 0; i--) {
            func_8001BC4C((byte *)frames[i]);
            controller_wait(10);
        }
        controller_wait(180);
    }
}
