#include "frame_camera.h"
#include "action_calls.h"
#include "trigger_switch.h"

extern int view_height_above_floor, backdrop_hidden, field_802F1A74;
extern int trigger_window_words, trigger_window_min_y, trigger_window_max_y, trigger_window_y_mode;
extern short view_limits_locked, field_8009A8E2, field_800BF286, field_800C2450;
extern short field_801114EC, field_802ECE1A, field_802F1A80, temple_802F1A82;
extern int scene_trigger_count;
extern Trigger *scene_trigger;
extern int animation_find_cursor_word(Controller *, u16, short, short);
extern void player_fall_transition(void), trigger_lock_window_x(int), trigger_set_window_min_x(int), trigger_set_window_max_x(int);
extern void temple_check_fall_trigger(int);

#define VIEW field_80111DF8
#define ZONE scene_trigger[i]

void temple_scan_scene_triggers(void)
{
    int i, j, x, y, half;
    short right = 0, left = 0, old_left, old_right;
    Controller *c;

    field_802F1A74 = 0;
    trigger_window_y_mode = 0;
    VIEW.lock_x = 0;
    field_802ECE1A = 0;
    field_800C2450 = 0;
    for (;;) {
        controller_wait(2);
        backdrop_hidden = 0;
        field_8009A8E2 = 1;
        /* These copies are consumed only on an unlocked scan. */
        if (!view_limits_locked) {
            old_right = right;
            old_left = left;
            right = 0;
            left = 0;
            field_800BF286 = VIEW.lock_x;
            field_801114EC = VIEW.lock_y;
            VIEW.left = 0x80010000;
            VIEW.right = 0x7FFF0000;
            VIEW.lock_x = 0;
            VIEW.top = 0x80010000;
            VIEW.bottom = 0x7FFF0000;
            if (field_802F1A80)
                VIEW.bottom = (u32)field_802F1A80 << 8;
            else
                VIEW.bottom = 0x7FFF0000;
            trigger_window_y_mode = 0;
        }
        for (i = 0; i < scene_trigger_count; i++) {
            /* The four controller checks are strict, the player test inclusive. */
            if (i == 22) {
                for (j = 0; j < 4; j++) {
                    c = controller_find_masked(j + 2, 0xFFFF);
                    if (!c || !c->airborne_ticks)
                        continue;
                    x = c->actor->x >> 8;
                    y = c->actor->y >> 8;
                    if (y < ZONE.y && y > ZONE.y - ZONE.height) {
                        half = ZONE.width >> 1;
                        if (x > ZONE.x - half && x < ZONE.x + half)
                            c->actor->layer = 20;
                    }
                }
            }
            if (!ZONE.active || !ZONE.flags || !g_player_controller)
                continue;
            x = g_player_controller->actor->x >> 8;
            y = g_player_controller->actor->y >> 8;
            if (y > ZONE.y || y < ZONE.y - ZONE.height)
                continue;
            half = ZONE.width >> 1;
            if (x < ZONE.x - half || x > ZONE.x + half)
                continue;
            if (i == 6 && player_actor->y <= -0xA6200)
                temple_802F1A82 = 1;
            if (ZONE.flags & 0x800) {
                backdrop_hidden = 1;
            } else if (ZONE.flags & 0x30) {
                if (((i == 22) | (i == 27)) && g_player_controller->saved_entry != player_fall_transition) {
                    if (animation_find_cursor_word(g_player_controller, 0, 30, 5) != -1)
                        temple_check_fall_trigger(-2);
                    else
                        temple_check_fall_trigger(-1);
                    if (g_player_controller->saved_entry == player_fall_transition &&
                            (int)player_actor->velocity_x < 0x59999) {
                        player_actor->saved_velocity_x = 0x59999;
                        player_actor->velocity_x = 0x59999;
                    }
                } else {
                    temple_check_fall_trigger(i);
                }
            } else if (!view_limits_locked) {
                if (ZONE.flags & 0x200) {
                    trigger_window_y_mode = 1;
                    trigger_window_min_y = trigger_window_max_y =
                        ((u32)scene_floors[ZONE.arg0].y << 8) - view_height_above_floor - 0x1200;
                } else if (ZONE.flags & 0x100) {
                    trigger_set_window_min_x(i);
                    if (old_right)
                        trigger_window_words = 0;
                    left = 1;
                    if (i == 3)
                        trigger_window_max_y = ((u32)scene_floors[4].y << 8) - view_height_above_floor - 0x1200;
                } else if (ZONE.flags & 0x400) {
                    trigger_set_window_max_x(i);
                    right = 1;
                    if (old_left)
                        trigger_window_words = 0;
                } else if (ZONE.flags & 0x1000) {
                    trigger_lock_window_x(i);
                } else if ((ZONE.flags & 0x2000) && (i != 26 || g_player_controller->rope_attached)) {
                    field_8009A8E2 = 0;
                    if (VIEW.offset < -0x800)
                        VIEW.offset += 0x800;
                    else if (VIEW.offset > 0x800)
                        VIEW.offset -= 0x800;
                    else
                        VIEW.offset = 0;
                    stage_camera.width -= 8U;
                    if (stage_camera.width < 0)
                        stage_camera.width = 0;
                }
            }
        }
    }
}
