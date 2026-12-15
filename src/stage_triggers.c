#include "action_calls.h"
/* Trigger records are 0x3C bytes. Offsets +14 and +18 are tested as words. */
typedef struct {
    int x, y, field8, width, height, active, flags;
    byte pad1C[0x20];
} Trigger;
typedef struct {
    int field0, field4, field8, fieldC, field10, field14, field18, field1C;
} TriggerWindow;
extern Trigger *scene_trigger;
extern int scene_trigger_count, field_8009A8E4, field_80111E24, field_80111E08;
extern TriggerWindow trigger_window;
extern short field_8009FBE8, field_800C2450, field_800BF286, field_802ECE1A, field_801114EC;
extern u16 field_800C2406;
extern int stage_id;

/* One pass over the scene triggers that contain the player. The low flag
 * bits above bit 4 select a stage handler. The copy of flags is required
 * for the observed register assignment. */
#define TRIGGER_SCAN(handlers)                                                                \
if (field_8009FBE8 == 0) {                                                                    \
    field_800BF286 = trigger_window.field10;                                                  \
    field_801114EC = trigger_window.field1C;                                                  \
    trigger_window.field8 = 0x80010000;                                                       \
    trigger_window.fieldC = 0x7FFF0000;                                                       \
    trigger_window.field10 = 0;                                                               \
    trigger_window.field14 = 0x80010000;                                                      \
    if (stage_id != 4) {                                                                      \
        trigger_window.field18 = 0x7FFF0000;                                                  \
    } else {                                                                                  \
        int limit = player_actor->y - field_8009A8E4;                                         \
        if (trigger_window.field18 < limit) trigger_window.field18 = limit;                   \
    }                                                                                         \
    field_80111E24 = 0;                                                                       \
    for (i = 0; i < scene_trigger_count; i++) {                                               \
        int x = player_actor->x >> 8;                                                         \
        int y = player_actor->y >> 8;                                                         \
                                                                                              \
        if (scene_trigger[i].active && scene_trigger[i].y >= y && y >= scene_trigger[i].y - scene_trigger[i].height) {\
            int half = scene_trigger[i].width >> 1;                                           \
            if (x >= scene_trigger[i].x - half && scene_trigger[i].x + half >= x) {           \
                int flags = scene_trigger[i].flags;                                           \
                if (flags && !(flags & 0x8000)) {                                             \
                    int n = 0;                                                                \
                    int bit = 5;                                                              \
                    int mask = flags;                                                         \
                    if (!(mask & 0x10)) {                                                     \
                        int one = 1;                                                          \
                        do n++;                                                               \
                        while (!(mask & (one << bit++)));                                     \
                    }                                                                         \
                    handlers[n](i);                                                     \
                }                                                                             \
            }                                                                                 \
        }                                                                                     \
    }                                                                                         \
    if (field_800C2450 && field_800BF286 != trigger_window.field10) {                         \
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

void func_802F0018(void)
{
    int i;
    earth_802F5DD4 = 0;
    field_80111E24 = 0;
    trigger_window.field10 = 0;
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

void func_802F1E44(void)
{
    int i;
    prison_802F271E = 0;
    prison_802F271C = 0;
    prison_802F2710 = 0;
    field_80111E24 = 0;
    trigger_window.field10 = 0;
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

void func_802F0978(void)
{
    int i;
    field_80111E24 = 0;
    trigger_window.field10 = 0;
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
