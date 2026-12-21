#include "contact_bounds.h"
#include "action_calls.h"
#include "locomotion.h"

typedef struct {
    u16 test, field2;
    Process entry;
} Decision;
extern Decision field_8009A720, field_8009A718, field_8009A710, field_8009A708, field_8009A700,
    field_8009A6F8;
extern u32 field_8009A864, field_8009A6E4, field_8009A850, field_8009A82C, field_8009A834,
    field_800A3948[];
extern short field_8009AFF6;
extern byte field_800BF2E4;
extern u16 field_802C19CE;
extern void func_80007970(Decision *), func_80007914(u32);
extern int player_floor_test(void), func_8000789C(u32 *), func_800349C0(void),
    func_800086B4(void);
extern int func_80015F80(int), func_800343E8(void), func_80008AF8(void), func_80034458(void),
    func_8000889C(void);
extern void func_8000BE30(void), func_80004DF4(void), func_800055CC(void), func_800057C0(void);
extern void func_80006934(void), func_80005934(void), func_80006F8C(void), func_800067D4(void);
extern void func_80005718(void), func_80006A24(void), func_80008B48(void), func_80003E68(void);
extern void func_80008394(void), func_80006A84(void), func_80006B54(void), func_80032810(void);
extern void func_8002B2E4(void), func_80009C50(void), func_800062C0(void);
extern void func_80005DF4(int), func_80007A4C(int), func_80008174(int, Process),
    func_8000B630(u16, u32 *);
extern void func_8002B394(u16, u16, u32, u32), player_set_horizontal_velocity(byte *, u32);
#include "restart.h"

void func_800045A8(void)
{
    int status, level;
    u32 choice;
    if (g_player_controller->field6BC & 0x1000) func_80005D74();
    if (g_current_controller->actor->field78 == 11) {
        status = (u16)func_800349C0();
        if (status == 0x8000) {
            level = difficulty + g_current_controller->field6D0;
            if (level >= 8 || (level >= 4 && (u16)func_8000789C(&field_8009A864) == status))
                func_8000BE30();
            else
                func_80004DF4();
        }
    }
    choice = field_800A3948[g_current_controller->actor->field78];
    if ((u16)func_80004744() == 0x4000 || (g_current_controller->field6BC & 0x10)) {
        func_80007914(choice);
        return;
    }
    RESUME_WITH_TARGET(func_800069B0);
}
int func_80004744(void)
{
    if (player_floor_test() == 0x4000) return 0x4000;
    return (u16)func_8000789C(&field_8009A6E4);
}
void func_80004F78(void)
{
    if (g_current_controller->field6BC & 0x10) {
        controller_wait(1);
        func_8000B830();
    }
    func_80005ABC();
    g_current_controller->args[4] = (u32)func_80006934;
    func_800057E8();
    func_8000B830();
}
extern u32 field_800A3CDC[];
extern void func_800049DC(int, int), func_8000534C(void), func_800065A8(void);

void func_80005104(void)
{
    short variant;
    u32 choice = field_800A3CDC[g_current_controller->actor->field78];
    func_800049DC(64, 70);
    if (g_player_controller->field6BC & 0x1000) func_80005D74();
    if (difficulty + g_current_controller->field6D0 >= 5) RESUME_WITH_TARGET(func_8000534C);
    if ((u16)func_800349C0() == 0x8000 && !(g_current_controller->field6BC & 0x20))
        RESUME_WITH_TARGET(func_800065A8);
    if ((u16)strike_test_input_block(&variant, 0) == 0x4000 && func_80016008(200) == 0x8000 &&
        !(g_current_controller->field6BC & 0x40))
        RESUME_WITH_TARGET(func_80006A84);
    func_80007914(choice);
}

void func_80005524(void)
{
    if (g_current_controller->field6BC & 0x10) RESUME(func_80008248);
    func_800055CC();
    func_8000B830();
}
void func_80005768(void)
{
    u32 entry = g_current_controller->args[4];
    func_80005B50();
    g_current_controller->args[4] = entry;
    g_current_controller->field680 = entry;
    func_8002B394(g_current_controller->arg0, (u32)g_current_controller->records,
                  g_current_controller->args[7], g_current_controller->args[4]);
}
void func_800057E8(void)
{
    u32 entry = g_current_controller->args[4];
    func_80005ABC();
    g_current_controller->field680 = entry;
    func_8002B394(g_current_controller->arg0, (u32)g_current_controller->records,
                  g_current_controller->args[7], g_current_controller->args[4]);
}
void func_800058D0(void)
{
    func_80005ABC();
    if (difficulty + g_current_controller->field6D0 < 4) {
        func_800057C0();
        return;
    }
    g_current_controller->args[4] = (u32)func_80005934;
    func_800057E8();
}
void func_80005D74(void)
{
    int ticks = 1200;
    if (!g_current_controller->field6AC && !field_8009AFF6 && !field_800BF2E4) {
        field_802C19CE--;
        ticks = (u16)(func_80015F80(64) + 47);
    }
    func_80005DF4(ticks);
    func_8000B830();
}
void func_800061E0(void)
{
    int level = difficulty + g_current_controller->field6D0;
    Decision *decision;
    if (g_current_controller->field6AC || field_8009AFF6 || field_800BF2E4)
        decision = &field_8009A720;
    else if (level < 0)
        decision = &field_8009A718;
    else if (level < 2)
        decision = &field_8009A710;
    else if (level < 4)
        decision = &field_8009A708;
    else if (level < 6)
        decision = &field_8009A700;
    else if (level < 7)
        decision = &field_8009A6F8;
    else
        return;
    func_80007970(decision);
}
void func_800063A8(int unused)
{
    if ((u16)func_800086B4() == 0x8000 || player_floor_test() == 0x8000) RESUME(func_80006F8C);
    func_8000B830();
}
void func_800066C4(void)
{
    if (g_current_controller->field6BC & 0x10) RESUME_WITH_TARGET(func_80008248);
    g_current_controller->args[4] = (u32)func_800067D4;
    RESUME_WITH_TARGET(func_80005718);
}
void func_800068A4(void)
{
    g_current_controller->args[4] = (u32)func_80006934;
    RESUME(func_80005718);
}
void func_800069B0(void)
{
    if (g_current_controller->actor->render & 0x100) func_8000B830();
    if (g_current_controller->field6BC & 0x10) func_8000B830();
    func_80031FB4((u32)func_80006A24);
    func_8000B830();
}
void func_80007970(Decision *decision)
{
    if (func_80016008(decision->test) != 0x4000) {
        byte *stack;
        SAVE_ENTRY();
        g_current_controller->saved_entry = decision->entry;
        stack = (byte *)g_current_controller + 0x620;
        g_current_controller->sp = stack;
        g_current_controller->saved = stack;
        g_current_controller->entry = decision->entry;
        func_8007CB84(&g_current_controller->entry);
    }
}
void func_80007C70(void)
{
    g_current_controller->saved_entry = func_80007C70;
    if ((u16)func_800343E8() != 0x8000) {
        actor_clear_motion(g_current_controller->actor);
        animation_select_stream(0, 3);
        animation_rate_init(2);
        do {
            controller_wait(1);
            func_80008B48();
            animation_rate_advance();
        } while (*(u32 *)g_current_controller->stream);
    }
}
void func_80007F0C(void)
{
    if (!(g_current_controller->field6BC & 8))
        func_80007FF4();
    else
        RESUME_WITH_TARGET(func_80008248);
    if ((u16)func_800343E8() == 0x4000) {
        animation_select_stream(0, 5);
        animation_play_phase(4);
    }
    func_80007A4C(0x100);
    func_8000814C();
    func_80003E68();
}
void func_80007FF4(void)
{
    g_current_controller->action = 0x302;
    actor_clear_motion(g_current_controller->actor);
    func_80031EF0(g_current_controller->actor);
    animation_select_stream(0, 4);
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(1);
    animation_advance((byte *)g_current_controller->actor);
    animation_play_phase(1);
}
void func_800080A4(void)
{
    if (g_current_controller->field6BC & 0x40) RESUME_WITH_TARGET(func_80008394);
    func_80008174(4, func_80006A84);
}
void func_8000814C(void)
{
    func_80008174(8, func_80006B54);
}
void func_80008248(void)
{
    if (g_current_controller->field6BC & 0x80) {
        func_80007A4C(0x80);
        func_8000B830();
    }
    func_80031EF0(g_current_controller->actor);
    func_80032810();
    func_80007A4C(0x80);
    func_8000B830();
}
void func_80008530(void)
{
    actor_prepare_backward_step();
    animation_rate_init(g_current_controller->arg0);
    player_set_horizontal_velocity((byte *)g_current_controller->actor,
                                   (u32)g_current_controller->records);
    animation_select_stream(0, g_current_controller->args[0]);
}
void func_80008590(void)
{
    actor_prepare_forward_step();
    animation_rate_init(g_current_controller->arg0);
    player_set_horizontal_velocity((byte *)g_current_controller->actor,
                                   (u32)g_current_controller->records);
    animation_select_stream(0, g_current_controller->args[0]);
}
int func_80008A30(void)
{
    Controller *saved = g_current_controller;
    Actor *actor = saved->actor;
    int result;
    g_current_controller = g_player_controller;
    result = (u16)func_80008AF8();
    g_current_controller = saved;
    saved->actor = actor;
    return result;
}
extern void func_8000AE4C(void);
extern u32 field_8009A7B4, field_8009A7D8, field_8009A7E0, field_8009A808;

void func_80009584(void)
{
    func_8000B630((u16)controller_other_player_action(g_current_controller), &field_8009A7B4);
}

extern int func_80009D64(void);
extern void func_80004800(short *, int);

void func_800098BC(void)
{
    if (difficulty + g_current_controller->field6D0 < 3) {
        g_current_controller->args[6] = g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    func_800080A4();
    if (!func_80009D64()) {
        g_current_controller->args[6] = g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    RESUME(func_80008394);
}

void func_800099B0(void)
{
    short value = 0x30;
    int x = g_current_controller->actor->x >> 8;
    int other = g_player_controller->actor->x >> 8;
    int dx = x - other;
    if (dx >= 0) {
        if (dx >= 201) goto distant;
    } else if (other - x >= 201) {
distant:
        func_800058D0();
    }
    func_80004800(&value, 57);
    if (player_floor_test() == 0x4000) func_800045A8();
    if ((int)((u32)g_current_controller->field640->floor_y -
              ((short)(g_current_controller->field63C->y >> 16))) < 15)
        func_80006B54();
    func_800069B0();
}

void func_80009A8C(void)
{
    if (g_current_controller->field6BC & 8) RESUME(func_80008394);
    func_8002B2E4();
    func_80009BB4();
    func_80009C50();
    func_800062C0();
}
void func_80009BB4(void)
{
    u32 value;
    g_current_controller->args[6] = 32;
    do {
        controller_wait(1);
        if (!--g_current_controller->args[6] || controller_find_masked(0x700, 0xF00)) return;
        value = controller_other_player_action(g_current_controller);
        g_current_controller->records = (struct Pickup *)value;
        if ((value == 0x604) | (value == 0)) return;
    } while (value < 0x100);
}
void func_8000A41C(void)
{
    func_8000B630((u16)controller_other_player_action(g_current_controller), &field_8009A7D8);
}

void func_8000A520(void)
{
    func_8000B630((u16)controller_other_player_action(g_current_controller), &field_8009A7E0);
}

extern int func_80008818(void);
extern void func_80005F1C(int, Process), func_800089A8(void);
void func_8000A558(void)
{
    int x, px, dx;
    if ((u16)func_80008818() == 0x4000) {
        x = g_current_controller->actor->x >> 8;
        px = g_player_controller->actor->x >> 8;
        dx = x - px;
        if (dx >= 0) {
            if (dx < 57) goto close;
        } else if (px - x < 57) {
        close:
            RESUME_WITH_TARGET(func_80008248);
        }
        if ((u16)func_8000889C() == 0x8000) goto restart;
    } else if ((u16)func_8000889C() != 0x8000) {
        int ax = g_current_controller->actor->x >> 8, bx = g_player_controller->actor->x >> 8;
        int gap = ax - bx;
        if (gap >= 0) {
            if (gap < 144) goto near;
        } else if (bx - ax < 144) {
        near:
            RESUME_WITH_TARGET(func_80008248);
        }
        if (func_80016008(500) == 0x4000) RESUME_WITH_TARGET(func_80005524);
        func_80005F1C(48, func_800089A8);
        {
            int a = g_current_controller->actor->x >> 8,
                b = g_player_controller->actor->x >> 8;
            int distance = a - b;
            if (distance >= 0) {
                if (distance >= 144) goto far;
            } else if (b - a >= 144) {
            far:
                func_8000B830();
            }
        }
    restart:
        RESUME_WITH_TARGET(func_80008248);
    }
    g_current_controller->args[6] = g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void func_8000AC44(void)
{
    func_8000AE4C();
    func_8000B630((u16)controller_other_player_action(g_current_controller), &field_8009A808);
}

void func_8000B0E4(int value)
{
    if (func_80034458() != 0x4000) {
        int x = g_current_controller->actor->x >> 8, px = g_player_controller->actor->x >> 8;
        int distance = x - px;
        if (distance < 0) distance = px - x;
        if (distance >= 201) {
            g_current_controller->field6A4 = 0;
            g_current_controller->args[6] = g_current_controller->field698;
            g_current_controller->args[7] = g_current_controller->field694;
            return;
        }
        if (distance < 180) func_80008248();
        func_8000B630(value, &field_8009A82C);
    }
    g_current_controller->args[6] = g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}
void func_8000B208(int value)
{
    int x, px, distance;
    if ((u16)func_8000889C() == 0x8000) func_8000B630(value, &field_8009A834);
    x = g_current_controller->actor->x >> 8;
    px = g_player_controller->actor->x >> 8;
    distance = x - px;
    if (distance >= 0) {
        if (distance < 170) goto near;
    } else if (px - x < 170) {
    near:
        if (g_current_controller->field6BC & 0x40) {
            RESUME_WITH_TARGET(func_80008248);
        } else
            func_80006A84();
    }
    g_current_controller->args[6] = g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}
void func_8000B594(int ticks)
{
    g_current_controller->saved_entry = (Process)func_8000B594;
    g_current_controller->field6A4 = 0;
    animation_rate_init(ticks);
    do {
        controller_wait(1);
        animation_rate_advance();
        func_80008B48();
    } while (*(u32 *)g_current_controller->stream);
    func_800328FC(g_current_controller->actor);
}
int func_8000B608(void)
{
    return (u16)func_8000789C(&field_8009A850);
}
