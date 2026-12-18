#include "action_calls.h"

typedef struct {
    u16 window;
    u16 animation;
    u16 timing;
    u16 recovery;
    u16 strike;       /* strike index in high byte, condition in low byte */
    u16 pad;
    int next;
} ComboRecord;

typedef int (*ComboCondition)(void);

extern Actor *actor_802E83DC;
extern u16 *field_8009AF98[];
extern short field_802E8294[], field_802E7E04[], field_800C11D0[];
extern short field_800C1240[], field_800C11EE[];
extern u32 field_800A1170[];

/* The controller scratch word at +0x6F8 holds a side index here. */
#define SIDE ((int)g_current_controller->records)
#define EXTRA_BUTTONS (g_current_controller->args[0])
#define PREVIOUS_EVENT (g_current_controller->args[6])

u16 func_8004D764(int *cursor)
{
    ComboRecord *record = (ComboRecord *)*cursor;
    u16 *history;

    do {
        g_current_controller->field71C = record->timing & 0xF;
        /* Only the first pointer in each pair is used. */
        history = field_8009AF98[g_current_controller->field71C * 2];
        if (actor_802E83DC == g_current_controller->actor)
            history++;
        if (*history) {
            /* Count active inputs except the last accepted event. */
            EXTRA_BUTTONS = 0;
            g_current_controller->records = (struct Pickup *)(player_actor != g_current_controller->actor);
            if (((u16 *)field_802E8294)[SIDE] && PREVIOUS_EVENT != 0)
                EXTRA_BUTTONS++;
            if (((u16 *)field_802E7E04)[SIDE] && PREVIOUS_EVENT != 1)
                EXTRA_BUTTONS++;
            if (((u16 *)field_800C11D0)[SIDE] && PREVIOUS_EVENT != 2)
                EXTRA_BUTTONS++;
            if (((u16 *)field_800C1240)[SIDE] && PREVIOUS_EVENT != 3)
                EXTRA_BUTTONS++;
            if (((u16 *)field_800C11EE)[SIDE] && PREVIOUS_EVENT != 4)
                EXTRA_BUTTONS++;

            if (EXTRA_BUTTONS < 2) {
                g_current_controller->arg0 = record->strike & 0xFF;
                if (g_current_controller->arg0) {
                    g_current_controller->arg0--;
                    if ((u16)((ComboCondition)field_800A1170[g_current_controller->arg0])() == 0x4000)
                        goto advance;
                }
                *cursor = (int)record;
                return 0x8000;
            }
        }
advance:
        if (record->window & 0x8000)
            break;
        record++;
    } while (1);
    return 0x4000;
}
