#include "trigger_switch.h"
extern Trigger *scene_trigger;
extern int field_8009A8E4, field_80111E24;
extern short field_802ECE1A, field_801114EC;

void trigger_lock_window_to_floor(int index)
{
    register Trigger *base __asm__("$2") = scene_trigger;
    Trigger *t = (Trigger *)((u32)index * sizeof(Trigger) + (u32)base);

    if (t->field20 && !t->field24) {
        if (!g_player_controller->field6B2) {
            t->field24 = 1;
            field_801114EC = 1;
            field_802ECE1A = 1;
            /* Keep the previous flag store ahead of the window word. */
            __asm__("" : : "m"(field_80111E24), "m"(field_801114EC));
            field_80111E24 = 1;
            trigger_window.min_y = trigger_window.max_y =
                ((u32)field_800C2568[t->field1C].field4 << 8) - field_8009A8E4;
        }
    } else {
        field_802ECE1A = 1;
        field_80111E24 = 1;
        trigger_window.min_y = trigger_window.max_y =
            ((u32)field_800C2568[t->field1C].field4 << 8) - field_8009A8E4;
    }
}
