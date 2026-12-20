#include "fortress_lifts.h"

extern int field_8009A8E4;
extern byte field_8009F988[];
extern short field_8009FBE8;
extern byte field_800BF2E4;
extern int field_800EEC1C;

/* Local view spans two earlier scale/offset words and the trigger
 * window at 80111E08. Only the observed fields are used. */
extern struct {
    int field0, field4, field8, fieldC, field10;
    TriggerWindow window;
} field_80111DF4;

extern void func_80064C18(int, int, int);
extern void func_80081148(int);
extern short g_stage_selector;
extern void pickup_action(void);
extern byte field_802F1730[5][5];

#define WINDOW field_80111DF4.window
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define FLOOR_Y(i) LIFT_FLOOR(i).field4
#define PLAYER_X (player_actor->x >> 8)
#define PLAYER_Y (player_actor->y >> 8)

void fortress_update_lifts(void)
{
    short i, step;
    int id, left, right;
    Controller *other;

    if (g_stage_selector >= 2 && g_stage_selector <= 6) {
        for (i = 1; i <= field_802F1730[g_stage_selector - 2][0]; i++) {
            id = field_802F1730[g_stage_selector - 2][i];
            FLOOR_Y(id) = LIFT(id).top;
            LIFT_REGION(id).y -= LIFT(id).bottom - LIFT(id).top;
            LIFT_TRIGGER(id).height += LIFT(id).bottom - LIFT(id).top;
        }
    }

    for (;;) {
        for (i = 0; i < 12; i++) {
            left = LIFT_FLOOR(i).field0 + LIFT_FLOOR(i).field10;
            right = LIFT_FLOOR(i).field0 + LIFT_FLOOR(i).field18;
            if (PLAYER_Y != FLOOR_Y(i) || PLAYER_X <= left || PLAYER_X >= right)
                continue;

            /* The player must be inside. Classes 2 and 3 also block on the edges. */
            other = controller_find_masked(2, 0xFFFF);
            if (other && (other->actor->x >> 8) >= left && (other->actor->x >> 8) <= right)
                continue;
            other = controller_find_masked(3, 0xFFFF);
            if (other && (other->actor->x >> 8) >= left && (other->actor->x >> 8) <= right)
                continue;

            step = 0;
            if ((*g_player_controller->input & 0x22) == 0x22 &&
                FLOOR_Y(i) != LIFT(i).top && g_player_controller->action == 0x303)
                step = -5;
            /* Preserve the second input test even if the first passed. */
            if ((*g_player_controller->input & 0x82) == 0x82 &&
                FLOOR_Y(i) != LIFT(i).bottom && g_player_controller->action == 0x303)
                step = 5;

            if (!step)
                continue;
            field_800BF2E4 = 1;
            field_800EEC1C = 1;
            actor_set_input_map(player_actor, (int)field_8009F988);
            field_800BF308 = 1;
            g_player_controller->request = 0;
            install_action(g_player_controller, pickup_action);
            WINDOW.x_mode = 1;
            field_8009FBE8 = 1;
            WINDOW.min_x = WINDOW.max_x = (u32)LIFT_REGION(i).x << 8;
            WINDOW.field0 = 0;
            func_80064C18(0x1EE, 0x14, 0x3F);

            do {
                FLOOR_Y(i) += step;
                LIFT_REGION(i).y += step;
                LIFT_TRIGGER(i).height -= step;
                WINDOW.max_y = ((u32)FLOOR_Y(i) << 8) - field_8009A8E4 -
                                 field_80111DF4.field8 - ((u32)field_80111DF4.field0 << 7);
                if ((PLAYER_X <= left || PLAYER_X >= right) && !g_player_controller->field6B2) {
                    if (ABS(PLAYER_Y - LIFT(i).top) < ABS(PLAYER_Y - LIFT(i).bottom))
                        step = -5;
                    else
                        step = 5;
                }
                controller_wait(2);
                if ((step == -5 && FLOOR_Y(i) == LIFT(i).top + 50) ||
                    (step == 5 && FLOOR_Y(i) == LIFT(i).bottom - 50)) {
                    func_80081148(0x14);
                    func_80064C18(0x1EF, 0, 0x3F);
                }
            } while (FLOOR_Y(i) != LIFT(i).top && FLOOR_Y(i) != LIFT(i).bottom);

            func_80081148(0x14);
            if (field_8009FBE8) {
                field_8009FBE8 = 0;
                WINDOW.x_mode = 0;
                WINDOW.min_x = 0x80010000;
                WINDOW.max_x = 0x7FFF0000;
                WINDOW.max_y = 0x7FFF0000;
                WINDOW.field0 = 0;
            }
            field_800EEC1C = 0;
            field_800BF2E4 = 0;
        }
        controller_wait(2);
    }
}
