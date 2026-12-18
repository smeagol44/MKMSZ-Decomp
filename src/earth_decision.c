#include "action_calls.h"

typedef struct { byte pad[0x2C]; int x, y; byte pad34[0x10]; int frame; } Pose;

extern short D_800C25A2;
extern Controller *field_800C11CC;
extern Pose *field_8010BCA0;
extern Actor *field_802C1900;
extern byte *field_802E829C;
extern int func_800343E8(void);
extern void func_80067BF4(void);
extern void func_80067CD0(byte *base, int index);
extern void func_80069164(void);
extern void func_80069DBC(void);
extern void func_80069F5C(void);
extern void func_8006A0A8(void);
extern void func_8006A1F4(void);
extern void func_80069A20(void);
extern int overlay_target_802EF288(void);

#define ACTION_210_OR_215() ((g_player_controller->action == 0x210) | (g_player_controller->action == 0x215))

static __inline__ int anchor_delta(int direction)
{
    u32 dx = (u32)field_8010BCA0[14].x << 8;
    u32 x = field_802C1900->x;
    u32 px = player_actor->x;
    if (!(field_802C1900->render & 0x10)) {
        if (direction < 0)
            return px - (x - dx);
        return (x - dx) - px;
    }
    if (direction < 0)
        return px - (dx + x);
    return (dx + x) - px;
}

static __inline__ int swap_word(u32 u)
{
    return (u >> 24) | (((int)u >> 8) & 0xFF00) | ((u << 8) & 0xFF0000) | (u << 24);
}

void func_8006881C(void)
{
    int distance, react;

    if (g_player_controller->action == 0x502)
        return;

    /* The sign test and the two distance paths each read pose 14.
     * Keep both facing branches and the second set of reads. */
    {
        u32 dx = (u32)field_8010BCA0[14].x << 8;
        u32 x = field_802C1900->x;
        u32 px = player_actor->x;
        if (!(field_802C1900->render & 0x10)) {
            if ((int)((x - dx) - px) < 0)
                goto negative;
            goto positive;
        }
        if ((int)((dx + x) - px) < 0) {
negative:
            distance = anchor_delta(-1);
        } else {
positive:
            distance = anchor_delta(1);
        }
    }
    if (distance < 0x4650 && ACTION_210_OR_215()) {
        g_current_controller->action = 0x100;
        func_80069F5C();
        return;
    }
    if (g_current_controller->action == 0x305 && (func_800343E8() & 0xFFFF) == 0x8000) {
        func_80067CD0(field_802E829C, 1);
        field_8010BCA0->frame = swap_word(((u32 *)g_current_controller->stream)[1]);
        func_80067BF4();
    }
    g_current_controller->action = 0x100;
    react = 0;
    if (((g_player_controller->action == 0x302) | (g_player_controller->action == 0x106)) ||
        g_player_controller->action == 0x107 || g_player_controller->action == 0x108 || ACTION_210_OR_215())
        react = 1;
    if (overlay_target_802EF288() || (int)field_800C11CC->args[1] >= D_800C25A2) {
        func_80069164();
        field_800C11CC->args[1] = 0;
        return;
    }
    field_800C11CC->args[1] = 0;
    if (distance < 0x4650 || ACTION_210_OR_215()) {
        if (react)
            func_80069F5C();
        else if (func_80016008(750) == 0x8000)
            func_8006A0A8();
        else
            func_80069DBC();
    } else if (react || func_80016008(500) == 0x8000) {
        func_80069DBC();
    } else if (func_80016008(250) == 0x8000 || distance < 0x7148) {
        func_8006A1F4();
    } else if (func_80016008(750) == 0x8000) {
        func_80069A20();
    } else {
        func_80069164();
    }
}
