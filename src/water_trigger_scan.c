#include "action_calls.h"
#include "trigger_switch.h"

extern Trigger *scene_trigger, *field_802F2E78;
extern int scene_trigger_count, D_800BF2E0, D_801AE43C, D_802F297C;
extern short field_8009FBE8;
extern int field_8009FBF0, field_800C11FC;
extern u16 field_800C2406;
extern int field_802F2E60, field_802F2E6C, field_802F2E84, field_802F2EA0, field_802F2EA8;
extern void water_802EDC04(void);
extern void func_802EDC0C(Trigger *), func_802EE624(Trigger *), func_802EEB34(void);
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
    controller_clone_alloc(0x15, func_802EEB34); \
}

void func_802ED7A8(void)
{
    byte unused[8];  /* Leave saved s0 at sp + 0x20. */
    int i;
    register u32 offset __asm__("$16");
    View *view;
    int *xPtr, *yPtr;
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
    xPtr = &WINDOW.field10;
    limit = 0x400;
    yPtr = &WINDOW.field1C;

    for (;;) {
        controller_wait(2);
        D_802F297C = 0;
        field_802F2EA8 = 0;
        if (player_actor)
            player_actor->render &= 0xF7FF;
        view->field0 = 0x40;
        if (!field_8009FBE8) {
            int lowX = D_800BF2E0;
            int highX = D_801AE43C;
            int lowY = field_800C11FC;
            int highY = field_802909EC;
            /* Load the four bounds before either previous value. */
            __asm__("" : : : "memory");
            previousX = WINDOW.field10;
            previousY = WINDOW.field1C;
            field_802F2E84 = 0;
            WINDOW.field10 = 0;
            WINDOW.field1C = 0;
            field_8009FBF8 = 0;
            field_8009FC08 = 0;
            field_8009FBF0 = 0;
            WINDOW.field8 = lowX;
            WINDOW.fieldC = highX;
            WINDOW.field14 = lowY;
            WINDOW.field18 = highY;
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
                    Trigger *p;
                    /* The scan reloads the trigger table after both shifts. */
                    __asm__("" : : "r"(x), "r"(y) : "memory", "$3");
                    p = (Trigger *)(offset + (u32)scene_trigger);
                    if (p->y >= y && y >= (int)((u32)p->y - p->height)) {
                        int half = p->width >> 1;
                        if (x >= (int)((u32)p->x - half) && (int)((u32)p->x + half) >= x) {
                            switch (p->flags & 0xC000U) {
                            case 0:
                                water_802EDC04();
                                break;
                            case 0x4000:
                                break;
                            case 0x8000:
                                func_802EDC0C(p);
                                break;
                            case 0xC000:
                                func_802EE624(p);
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
        if (previousX != *xPtr && WINDOW_BASE(xPtr, 0x10) == limit)
            WINDOW_BASE(xPtr, 0x10) = 0;
        if (previousY != *yPtr && *yPtr == 1 && WINDOW_BASE(yPtr, 0x1C) == limit)
            WINDOW_BASE(yPtr, 0x1C) = 0;
    }
}
