#include "action_calls.h"
#include "scene_trigger.h"

/* The symbols field_80111E08 and field_80111E24 resolve to trigger_window
 * and trigger_window.y_mode at link time. Keep the separate accesses
 * for the original relocations. */
extern Trigger *scene_trigger;
extern int scene_trigger_count, field_8009A8E4, field_80111E24, field_80111E08;
extern short field_8009FBE8, field_800C2450, field_800BF286, field_802ECE1A, field_801114EC;
extern u16 field_800C2406;
extern int stage_id;

/* One pass over the scene triggers that contain the player. Bit 4
 * selects handler 0, then the first set bit from 5 up selects 1, 2, ...
 * As in the ROM, the scan requires a valid bit and a table entry for it.
 * Keep the copy of flags for the observed register assignment. */
#define TRIGGER_SCAN(handlers)                                                                \
if (field_8009FBE8 == 0) {                                                                    \
    field_800BF286 = trigger_window.x_mode;                                                   \
    field_801114EC = trigger_window.y_mode;                                                   \
    trigger_window.min_x = 0x80010000;                                                        \
    trigger_window.max_x = 0x7FFF0000;                                                        \
    trigger_window.x_mode = 0;                                                                \
    trigger_window.min_y = 0x80010000;                                                        \
    if (stage_id != 4) {                                                                      \
        trigger_window.max_y = 0x7FFF0000;                                                    \
    } else {                                                                                  \
        int limit = player_actor->y - field_8009A8E4;                                         \
        if (trigger_window.max_y < limit) trigger_window.max_y = limit;                       \
    }                                                                                         \
    field_80111E24 = 0;                                                                       \
    for (i = 0; i < scene_trigger_count; i++) {                                               \
        int x = player_actor->x >> 8;                                                         \
        int y = player_actor->y >> 8;                                                         \
                                                                                              \
        if (scene_trigger[i].active && scene_trigger[i].y >= y &&                             \
            y >= scene_trigger[i].y - scene_trigger[i].height) {                              \
            int half_width = scene_trigger[i].width >> 1;                                     \
            if (x >= scene_trigger[i].x - half_width && scene_trigger[i].x + half_width >= x) {\
                int flags = scene_trigger[i].flags;                                           \
                if (flags && !(flags & 0x8000)) {                                             \
                    int handler = 0;                                                          \
                    int next_bit = 5;                                                         \
                    int mask = flags;                                                         \
                    if (!(mask & 0x10)) {                                                     \
                        int one = 1;                                                          \
                        do handler++;                                                         \
                        while (!(mask & (one << next_bit++)));                                \
                    }                                                                         \
                    handlers[handler](i);                                                     \
                }                                                                             \
            }                                                                                 \
        }                                                                                     \
    }                                                                                         \
    if (field_800C2450 && field_800BF286 != trigger_window.x_mode) {                          \
        trigger_window.field0 = 0;                                                            \
        field_800C2450 = 0;                                                                   \
    }                                                                                         \
    if (field_802ECE1A && field_801114EC != field_80111E24) {                                 \
        field_80111E08 = 0;                                                                   \
        field_802ECE1A = 0;                                                                   \
    }                                                                                         \
}

extern int earth_802F5DD4;
extern void (*earth_802F5DA8[])(int);

void earth_scan_scene_triggers(void)
{
    int i;
    earth_802F5DD4 = 0;
    field_80111E24 = 0;
    trigger_window.x_mode = 0;
    field_802ECE1A = 0;
    field_800C2450 = 0;
    field_8009FBE8 = 0;
    for (;;) {
        field_800C2406 = 0;
        TRIGGER_SCAN(earth_802F5DA8);
        controller_wait(2);
    }
}

extern short prison_802F271E;
extern byte prison_802F271C, prison_802F2710;
extern void (*prison_802F26A8[])(int);

void prison_scan_scene_triggers(void)
{
    int i;
    prison_802F271E = 0;
    prison_802F271C = 0;
    prison_802F2710 = 0;
    field_80111E24 = 0;
    trigger_window.x_mode = 0;
    field_802ECE1A = 0;
    field_800C2450 = 0;
    field_8009FBE8 = 0;
    for (;;) {
        TRIGGER_SCAN(prison_802F26A8);
        controller_wait(2);
    }
}

extern int field_8009FBF0;
extern void (*fortress_802F174C[])(int);

void fortress_scan_scene_triggers(void)
{
    int i;
    field_80111E24 = 0;
    trigger_window.x_mode = 0;
    field_802ECE1A = 0;
    field_800C2450 = 0;
    field_8009FBE8 = 0;
    for (;;) {
        if (player_actor->y < -0x139400)
            field_8009FBF0 = 0;
        else
            field_8009FBF0 = 1;
        TRIGGER_SCAN(fortress_802F174C);
        controller_wait(2);
    }
}
