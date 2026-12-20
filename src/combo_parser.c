#include "action_calls.h"
#include "restart.h"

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

u16 func_8004D764(int *cursor);

extern u16 func_8002BA04(int, u16);
extern void func_8004D9A8(u16), func_8004D9FC(void), func_80052EA8(void);
extern int func_8004DB90(void), func_80052810(Controller *, int, int), func_80055FBC(void);
extern int field_800B0D48[];

#define CURRENT ((ComboRecord *)cursor)

void func_8004D4C0(int cursor)
{
    /* The original compares this fixed mode to 2 before polling. */
    u16 mode = 1;
    u16 result;
    int delay;

    PREVIOUS_EVENT = 0;
    g_current_controller->action = 0x116;
    func_8004D9FC();
next_record:
    g_current_controller->arg0 = CURRENT->window & 0xFF;
    if (func_80055FBC() == 0x4000) {
        controller_wait(4);
    } else if ((short)mode != 2) {
        g_current_controller->timer = g_current_controller->arg0;
        controller_wait(3);
        g_current_controller->timer -= 3;
        do {
            controller_wait(1);
            result = func_8004D764(&cursor);
            if (result == 0x8000)
                break;
            g_current_controller->timer -= 3;
        } while (g_current_controller->timer);
        if (result != 0x8000) {
            delay = 5;
            goto recovery;
        }
    }
    if (func_8004DB90() == 0x4000)
        actor_clear_motion(g_current_controller->field63C);
    func_8004D9FC();
    PREVIOUS_EVENT = g_current_controller->field71C;
    /* The sentinel record carries a process entry in place of a link. */
    if (CURRENT->animation == 0x1111)
        ((Process)CURRENT->next)();
    func_8004D9A8(CURRENT->animation);
    animation_play_phase(CURRENT->timing >> 8);
    if (func_8002BA04(field_800B0D48[CURRENT->strike >> 8], 0) == 0x8000) {
        g_current_controller->args[5] = cursor;
        delay = CURRENT->next;
        if (delay < 0) {
            cursor = delay;
            goto next_record;
        }
        delay = (u16)delay;
    } else {
        controller_wait(16);
        delay = 5;
    }
recovery:
    controller_wait(delay);
    func_8004D9A8(CURRENT->recovery);
    if ((u16)func_80052810(g_current_controller, 210, 0) == 0x8000) {
        RESUME_WITH_TARGET(func_80052EA8);
    }
    animation_play_phase(4);
    func_800328FC(g_current_controller->actor);
}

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
