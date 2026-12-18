#include "action_calls.h"

typedef struct {
    int x, y, field8, width, height, active, flags;
    byte pad1C[0x20];
} Trigger;

typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[0x14];
} Region;

/* Extend the stage_triggers.c view through 80111E44/48. */
typedef struct {
    int field0, field4;
    int left, right, lock_x;
    int top, bottom, lock_y;
    byte pad20[0x1C];
    int x, y;
} TriggerWindow;

extern short field_8009FBE8;
extern short field_800BF286;
extern int field_800EEC1C;
extern short field_801114EC;
extern TriggerWindow trigger_window;
extern Region *field_80111FF8;
extern void func_80064C18(int slot, int arg, int value);
extern void func_802EF890(void);
extern short g_stage_selector;
extern void pickup_action(void);
extern u16 pickup_state;
extern Trigger *scene_trigger;
extern Trigger *field_802E729C;

void func_802EF9BC(void)
{
    /* The horizontal scratch coordinate becomes the step counter. */
    int x, y, half, old_x, old_y;
    u16 action;

    for (;;) {
        controller_wait(6);
        if (!(scene_trigger->flags & 0x80) || !scene_trigger->active)
            continue;
        x = g_player_controller->actor->x >> 8;
        y = g_player_controller->actor->y >> 8;
        if (y > scene_trigger->y || y < (int)((u32)scene_trigger->y - scene_trigger->height))
            continue;
        half = scene_trigger->width >> 1;
        if (x < (int)((u32)scene_trigger->x - half) || x > (int)((u32)scene_trigger->x + half))
            continue;
        if (!(player_actor->render & 0x10))
            continue;
        action = g_player_controller->action;
        if (action != 0x303 && action != 0x30C)
            continue;
        if (action != 0x30C) {
            if (action == 0x303 && (*g_player_controller->input & 2)) {
                pickup_state = 0x30C;
                g_player_controller->request = 0x16;
                install_action(g_player_controller, pickup_action);
            }
            continue;
        }
        controller_wait(12);
        scene_trigger->flags &= ~0x80;
        old_x = trigger_window.x;
        old_y = trigger_window.y;
        field_8009FBE8 = 1;
        field_800EEC1C = 1;
        trigger_window.lock_x = 1;
        trigger_window.x = trigger_window.right = trigger_window.left = -0xD8000;
        trigger_window.lock_y = 1;
        trigger_window.y = trigger_window.top = trigger_window.bottom = -0xB3A00;
        g_player_controller->request = 0;
        install_action(g_player_controller, pickup_action);
        func_80064C18(0x38, 0, 0x3F);
        for (x = 0; x < 10; x++) {
            field_802E729C[16].y -= 14U;
            field_80111FF8[296].y -= 14U;
            field_80111FF8[330].y -= 14U;
            controller_wait(4);
        }
        field_802E729C[16].y -= 730U;
        field_80111FF8[296].y -= 730U;
        field_80111FF8[330].y -= 730U;
        controller_wait(60);
        field_8009FBE8 = 0;
        trigger_window.lock_x = 0;
        field_800BF286 = 0;
        trigger_window.x = trigger_window.right = trigger_window.left = old_x;
        trigger_window.lock_y = 0;
        field_801114EC = 0;
        trigger_window.y = trigger_window.top = trigger_window.bottom = old_y;
        field_800EEC1C = 0;
        controller_clone_alloc(0x15, func_802EF890);
        g_stage_selector = 5;
        func_80028564();
    }
}
