#include "action_calls.h"
#include "trigger_switch.h"

extern Trigger *scene_trigger, *field_802F2E78;
extern int scene_trigger_count, D_800BF2E0, D_801AE43C, D_802F297C;
extern short field_8009FBE8;
extern int field_8009FBF0, field_800C11FC;
extern u16 field_800C2406;
extern int field_802F2E60, field_802F2E6C, field_802F2E84, field_802F2EA0, field_802F2EA8;
extern void water_trigger_stub(void);
extern void water_dispatch_trigger_event(Trigger *), water_apply_window_trigger(Trigger *), water_update_level_and_platforms(void);
typedef struct {
    int field0, field4, field8, fieldC, field10;
    TriggerWindow window;
} View;
extern View field_80111DF4;

#define WINDOW view->window
/* Both interior addresses refer back to trigger window +0 on o32. */
#define WINDOW_BASE(ptr, offset) (*(int *)((u32)(ptr) - (offset)))
/* The child reads the slot named records as a 32-bit region index. */
#define START(id, state) { \
    g_current_controller->arg0 = (id); \
    g_current_controller->records = (struct Pickup *)scene_trigger[i].field1C; \
    g_current_controller->args[0] = scene_trigger[i].field20; \
    (state) = 0; \
    scene_trigger[scene_trigger[i].field20].y += 16U; \
    g_current_controller->args[1] = (u32)&(state); \
    controller_clone_alloc(0x15, water_update_level_and_platforms); \
}

void water_scan_scene_triggers(void)
{
    byte unused[8];  /* Leave saved s0 at sp + 0x20. */
    int i;
    register u32 offset __asm__("$16");
    View *view;
    int *x_mode, *y_mode;
    int limit;
    register int previousX __asm__("$23");
    register int previousY __asm__("$22");

    for (i = 0; i < scene_trigger_count; i++) {
        if ((u16)scene_trigger[i].flags == 0x8030) {
            switch (scene_trigger[i].field24) {
            case 0:
                START(0, field_802F2EA0);
                field_802F2E78 = &scene_trigger[scene_trigger[i].field20];
                break;
            case 1:
                START(1, field_802F2E60);
                break;
            case 2:
                START(2, field_802F2E6C);
                break;
            }
        }
    }
    /* A locked first pass retains the resumed values of s7 and s6. */
    __asm__("" : "=r"(previousX), "=r"(previousY));
    view = &field_80111DF4;
    x_mode = &WINDOW.x_mode;
    limit = 0x400;
    y_mode = &WINDOW.y_mode;

    for (;;) {
        controller_wait(2);
        D_802F297C = 0;
        field_802F2EA8 = 0;
        if (player_actor)
            player_actor->render &= 0xF7FF;
        view->field0 = 0x40;
        if (!field_8009FBE8) {
            int min_x = D_800BF2E0;
            int max_x = D_801AE43C;
            int min_y = field_800C11FC;
            int max_y = field_802909EC;
            /* Load the four bounds before either previous value. */
            __asm__("" : : : "memory");
            previousX = WINDOW.x_mode;
            previousY = WINDOW.y_mode;
            field_802F2E84 = 0;
            WINDOW.x_mode = 0;
            WINDOW.y_mode = 0;
            field_8009FBF8 = 0;
            field_8009FC08 = 0;
            field_8009FBF0 = 0;
            WINDOW.min_x = min_x;
            WINDOW.max_x = max_x;
            WINDOW.min_y = min_y;
            WINDOW.max_y = max_y;
        }
        field_800C2406 = 0;
        i = 0;
        if (scene_trigger_count > 0) {
            offset = 0;
        scan: {
                register int flags __asm__("$4");
                Trigger *entry = (Trigger *)(offset + (u32)scene_trigger);
                if (entry->active && (flags = entry->flags) && g_player_controller) {
                    int x = g_player_controller->actor->x >> 8;
                    int y = g_player_controller->actor->y >> 8;
                    Trigger *trigger;
                    /* The scan reloads the trigger table after both shifts. */
                    __asm__("" : : "r"(x), "r"(y) : "memory", "$3");
                    trigger = (Trigger *)(offset + (u32)scene_trigger);
                    if (trigger->y >= y && y >= (int)((u32)trigger->y - trigger->height)) {
                        int half = trigger->width >> 1;
                        if (x >= (int)((u32)trigger->x - half) && (int)((u32)trigger->x + half) >= x) {
                            switch (trigger->flags & (u32)TRIGGER_ROUTE_MASK) {
                            case TRIGGER_ROUTE_STUB:
                                water_trigger_stub();
                                break;
                            case TRIGGER_ROUTE_SKIP:
                                break;
                            case TRIGGER_ROUTE_EVENT:
                                water_dispatch_trigger_event(trigger);
                                break;
                            case TRIGGER_ROUTE_WINDOW:
                                water_apply_window_trigger(trigger);
                                break;
                            }
                        }
                    }
                }
            }
            offset += sizeof(Trigger);
            if (++i < scene_trigger_count)
                goto scan;
        }
        if (previousX != *x_mode && WINDOW_BASE(x_mode, 0x10) == limit)
            WINDOW_BASE(x_mode, 0x10) = 0;
        if (previousY != *y_mode && *y_mode == 1 && WINDOW_BASE(y_mode, 0x1C) == limit)
            WINDOW_BASE(y_mode, 0x1C) = 0;
    }
}
