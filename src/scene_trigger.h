#ifndef MKMSZ_SCENE_TRIGGER_H
#define MKMSZ_SCENE_TRIGGER_H

/* The scene parser advances by 60 bytes. The overlap tests compare actor
 * coordinates >> 8 with [x - width/2, x + width/2] and [y - height, y].
 * Fire and Wind also test z. The payload depends on the stage and command. */
typedef struct {
    int x, y, z, width, height, active, flags;
    int field1C, field20, field24, field28, field2C;
    int field30, field34, field38;
} Trigger;
typedef char check_scene_trigger_stride[sizeof(Trigger) == 0x3C ? 1 : -1];

/* Shared by Bridge, Fire, Water and Wind. Earth, Prison and Fortress
 * instead select a handler by the first set bit at or above bit four. */
enum {
    TRIGGER_ROUTE_MASK = 0xC000,
    TRIGGER_ROUTE_STUB = 0,
    TRIGGER_ROUTE_SKIP = 0x4000,
    TRIGGER_ROUTE_EVENT = 0x8000,
    TRIGGER_ROUTE_WINDOW = 0xC000
};
#define TRIGGER_SUBTYPE(flags) (((flags) & 0xFF0u) >> 4)

/* Partial view from 80111E08 through the coordinate pair at 80111E44.
 * Both modes occupy words. Water subtype 15 sets x_mode to 2.
 * Coordinates normally use actor units. Preserve the open-ended sentinels
 * and unscaled writes such as Fire subtype 18. */
typedef struct {
    int field0, field4;
    int min_x, max_x, x_mode;
    int min_y, max_y, y_mode;
    int field20, field24;
    unsigned char pad28[0x14];
    int x, y;
} TriggerWindow;
typedef char check_window_view[sizeof(TriggerWindow) == 0x44 ? 1 : -1];
extern TriggerWindow trigger_window;

#endif
