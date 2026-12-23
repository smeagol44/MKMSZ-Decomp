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

extern Actor *second_fighter_actor;
extern u16 *field_8009AF98[];
extern short field_802E8294[], field_802E7E04[], field_800C11D0[];
extern short field_800C1240[], field_800C11EE[];
extern u32 field_800A1170[];

/* The controller scratch word at +0x6F8 holds a side index here. */
#define SIDE ((int)g_current_controller->arg1)
#define EXTRA_BUTTONS (g_current_controller->args[0])
#define PREVIOUS_EVENT (g_current_controller->args[6])

u16 combo_match_input(int *cursor);

extern u16 strike_query(int, u16);
extern void combo_select_animation(u16), combo_clear_presses(void), action_pushback_process(void);
extern int strike_target_is_airborne(void), fighter_wall_ahead(Controller *, int, int), controller_is_player(void);
extern int field_800B0D48[];

#define CURRENT ((ComboRecord *)cursor)

void combo_run(int cursor)
{
    /* The original compares this fixed mode to 2 before polling. */
    u16 mode = 1;
    u16 result;
    int delay;

    PREVIOUS_EVENT = 0;
    g_current_controller->action = 0x116;
    combo_clear_presses();
next_record:
    g_current_controller->arg0 = CURRENT->window & 0xFF;
    if (controller_is_player() == 0x4000) {
        controller_wait(4);
    } else if ((short)mode != 2) {
        g_current_controller->timer = g_current_controller->arg0;
        controller_wait(3);
        g_current_controller->timer -= 3;
        do {
            controller_wait(1);
            result = combo_match_input(&cursor);
            if (result == 0x8000)
                break;
            g_current_controller->timer -= 3;
        } while (g_current_controller->timer);
        if (result != 0x8000) {
            delay = 5;
            goto recovery;
        }
    }
    if (strike_target_is_airborne() == 0x4000)
        actor_clear_motion(g_current_controller->opponent_actor);
    combo_clear_presses();
    PREVIOUS_EVENT = g_current_controller->combo_event;
    /* The sentinel record carries a process entry in place of a link. */
    if (CURRENT->animation == 0x1111)
        ((Process)CURRENT->next)();
    combo_select_animation(CURRENT->animation);
    animation_play_phase(CURRENT->timing >> 8);
    if (strike_query(field_800B0D48[CURRENT->strike >> 8], 0) == 0x8000) {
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
    combo_select_animation(CURRENT->recovery);
    if ((u16)fighter_wall_ahead(g_current_controller, 210, 0) == 0x8000) {
        RESUME_WITH_TARGET(action_pushback_process);
    }
    animation_play_phase(4);
    action_exit(g_current_controller->actor);
}

u16 combo_match_input(int *cursor)
{
    ComboRecord *record = (ComboRecord *)*cursor;
    u16 *history;

    do {
        g_current_controller->combo_event = record->timing & 0xF;
        /* Only the first pointer in each pair is used. */
        history = field_8009AF98[g_current_controller->combo_event * 2];
        if (second_fighter_actor == g_current_controller->actor)
            history++;
        if (*history) {
            /* Count active inputs except the last accepted event. */
            EXTRA_BUTTONS = 0;
            g_current_controller->arg1 = (struct Pickup *)(player_actor != g_current_controller->actor);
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
