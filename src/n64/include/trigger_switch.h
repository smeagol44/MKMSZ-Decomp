#include "actors.h"
#include "scene_trigger.h"
#include "scene_floor.h"

extern SceneFloor *scene_floors;
extern int stage_view_mode, view_scale;
extern int view_divisor_target, view_divisor_override, view_divisor_duration;
extern int view_scale_target, view_scale_override, view_scale_duration, view_scale_default;
extern int stage_lower_bound;

/* All three stages copy trigger fields to the same offsets in this prefix. */
extern struct {
    int x, y;
    byte pad8[4];
    int width, height;
    byte pad14[4];
    int flags;
} field_802C0D60;

/* Shared cases in the Bridge, Water and Fire dispatchers. Keep the last two
 * stores in each arm so GCC can choose where to merge the common tails. */
#define COMMON_TRIGGER_CASES(p) \
    case 0:                                                                \
        stage_view_mode = 0;                                                \
        view_scale = 0x200;                                                \
        break;                                                             \
    case 1:                                                                \
        field_802C0D60.y = (p)->y;                                         \
        field_802C0D60.height = (p)->height;                               \
        field_802C0D60.flags = (p)->flags;                                 \
        break;                                                             \
    case 2:                                                                \
        field_802C0D60.x = (p)->x;                                         \
        field_802C0D60.width = (p)->width;                                 \
        field_802C0D60.flags = (p)->flags;                                 \
        break;                                                             \
    case 3:                                                                \
        stage_view_mode = 1;                                                \
        break;                                                             \
    case 4:                                                                \
        view_divisor_override = 1;                                                \
        view_divisor_target = (p)->arg0;                                     \
        view_divisor_duration = (p)->arg1;                                     \
        break;                                                             \
    case 5:                                                                \
        trigger_window.max_x = (u32)(p)->x << 8;                           \
        trigger_window.min_x = 0x90000000;                                 \
        trigger_window.x_mode = 1;                                         \
        trigger_window.min_angle = (p)->arg0;                             \
        trigger_window.max_angle = (p)->arg1;                             \
        break;                                                             \
    case 6:                                                                \
        trigger_window.max_x = 0x70000000;                                 \
        trigger_window.min_x = (u32)(p)->x << 8;                           \
        trigger_window.x_mode = 1;                                         \
        trigger_window.min_angle = (p)->arg0;                             \
        trigger_window.max_angle = (p)->arg1;                             \
        break;                                                             \
    case 7:                                                                \
        trigger_window.min_y = ((u32)(p)->y << 8) - ((u32)(p)->height << 7);\
        trigger_window.max_y = 0x70000000;                                 \
        trigger_window.y_mode = 1;                                         \
        trigger_window.min_angle = (p)->arg0;                             \
        trigger_window.max_angle = (p)->arg1;                             \
        break;                                                             \
    case 8:                                                                \
        trigger_window.max_y = (u32)(p)->y << 8;                           \
        trigger_window.min_y = 0x90000000;                                 \
        trigger_window.y_mode = 1;                                         \
        trigger_window.min_angle = (p)->arg0;                             \
        trigger_window.max_angle = (p)->arg1;                             \
        break;                                                             \
    case 9:                                                                \
        view_scale_override = 1;                                                \
        view_scale_target = (p)->arg0;                                     \
        view_scale_duration = (p)->arg1;                                     \
        break;                                                             \
    case 10:                                                               \
        view_scale_override = 1;                                                \
        view_scale_default = view_scale_target = (p)->arg0;                    \
        view_scale_duration = (p)->arg1;                                     \
        break
