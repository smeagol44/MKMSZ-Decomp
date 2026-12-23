#include "frame_camera.h"
#include "fortress_lifts.h"

extern int view_height_above_floor;
extern byte input_map_empty[];
extern short view_limits_locked;
extern byte enemies_held;
extern int gameplay_hold;

extern void sfx_play_panned(int, int, int);
extern void wess_stop_tag(int);
extern short g_stage_selector;
extern void pickup_action(void);
extern byte field_802F1730[5][5];

#define WINDOW field_80111DF4.window
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define FLOOR_Y(i) LIFT_FLOOR(i).y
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
            left = LIFT_FLOOR(i).x + LIFT_FLOOR(i).left;
            right = LIFT_FLOOR(i).x + LIFT_FLOOR(i).right;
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
            enemies_held = 1;
            gameplay_hold = 1;
            actor_set_input_map(player_actor, (int)input_map_empty);
            special_lock = 1;
            g_player_controller->request = 0;
            install_action(g_player_controller, pickup_action);
            WINDOW.x_mode = 1;
            view_limits_locked = 1;
            WINDOW.min_x = WINDOW.max_x = (u32)LIFT_REGION(i).x << 8;
            WINDOW.fade = 0;
            sfx_play_panned(0x1EE, 0x14, 0x3F);

            do {
                FLOOR_Y(i) += step;
                LIFT_REGION(i).y += step;
                LIFT_TRIGGER(i).height -= step;
                WINDOW.max_y = ((u32)FLOOR_Y(i) << 8) - view_height_above_floor -
                                 field_80111DF4.bias_y - ((u32)field_80111DF4.height << 7);
                if ((PLAYER_X <= left || PLAYER_X >= right) && !g_player_controller->airborne_ticks) {
                    if (ABS(PLAYER_Y - LIFT(i).top) < ABS(PLAYER_Y - LIFT(i).bottom))
                        step = -5;
                    else
                        step = 5;
                }
                controller_wait(2);
                if ((step == -5 && FLOOR_Y(i) == LIFT(i).top + 50) ||
                    (step == 5 && FLOOR_Y(i) == LIFT(i).bottom - 50)) {
                    wess_stop_tag(0x14);
                    sfx_play_panned(0x1EF, 0, 0x3F);
                }
            } while (FLOOR_Y(i) != LIFT(i).top && FLOOR_Y(i) != LIFT(i).bottom);

            wess_stop_tag(0x14);
            if (view_limits_locked) {
                view_limits_locked = 0;
                WINDOW.x_mode = 0;
                WINDOW.min_x = 0x80010000;
                WINDOW.max_x = 0x7FFF0000;
                WINDOW.max_y = 0x7FFF0000;
                WINDOW.fade = 0;
            }
            gameplay_hold = 0;
            enemies_held = 0;
        }
        controller_wait(2);
    }
}
