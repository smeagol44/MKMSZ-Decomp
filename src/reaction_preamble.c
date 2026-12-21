#include "actors.h"
#include "motion_status.h"

extern void sfx_stop_descriptor(int), func_80032AF8(Controller *);
extern void func_80053674(void), func_800536B0(void), func_80034658(void);

extern int field_802F6368, field_802F63E8, field_802F6468;
extern int field_802F64E8, field_802F6568, field_802F65E8;
extern Process field_800A1300[], field_800A132C[], field_800A13A4[];

/* Reaction preamble. The two callback slots are passed as o32 words. */
void reaction_preamble(int mode_word, int airborne, int subtype_word, int finish)
{
    Process handler;
    u16 mode = mode_word;
    u16 subtype = subtype_word;

    if (g_current_controller->actor->field78 == 8) {
        field_802F6368 = 0;
        field_802F63E8 = 0;
        field_802F6468 = 0;
        field_802F64E8 = 0;
        field_802F6568 = 0;
        field_802F65E8 = 0;
        sfx_stop_descriptor(0x77);
        sfx_stop_descriptor(0x76);
    }
    if (g_current_controller->actor->field78 == 0x1B)
        sfx_stop_descriptor(0x1C9);
    if (g_current_controller == g_player_controller)
        sfx_stop_descriptor(0x4A);
    if (g_current_controller->field6B0)
        func_80032AF8(g_current_controller);

    switch (mode) {
    case 0:
        g_current_controller->action = 0x503;
        func_80053674();
        goto common;
    case 1:
        airborne = 0;
        func_80053674();
        g_current_controller->field6CA++;
        g_current_controller->field6CC = 0;
        handler = field_800A132C[g_current_controller->actor->field78];
        goto dispatch;
    case 2:
        g_current_controller->action = 0x503;
        func_800536B0();
    common:
        handler = field_800A13A4[g_current_controller->actor->field78];
    dispatch:
        if (handler)
            handler();
        break;
    }

    if (subtype && g_current_controller->actor->field78 == 0x1D) {
        g_current_controller->field6CC--;
        /* 800A130C also serves as a byte table. Preserve the raw index. */
        (*(Process *)((u32)field_800A1300 + subtype * 4))();
    }
    if (g_current_controller->actor->field78 != 0x1D || g_current_controller->actor->tag != 0x40)
        func_80034658();
    if (airborne && controller_motion_status(g_current_controller->actor) == MOTION_STATUS_ACTIVE)
        ((Process)airborne)();
    if (finish)
        ((Process)finish)();
}
