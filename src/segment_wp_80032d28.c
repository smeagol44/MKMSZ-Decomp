#include "actors.h"
Controller *controller_clone_alloc(int type, Process entry);
void controller_remove_masked(u16 type, u16 mask);
extern void award_scaled_experience(Controller *, u16);
extern void D_80062908(void);
extern int stage_id;
extern int field_8011200C;
extern short field_800A63FC[];
extern u16 pickup_state;
extern u16 field_800BF308;

void func_80032D28(void)
{
    Controller *c;
    Controller *child;
    Actor *actor;
    u16 action;
    int t;

    c = g_current_controller;
    if (c->field654 != 0) {
        if (c == g_player_controller) {
            pickup_state = 0;
        }
        if (c->field6CC >= 2 && c != g_player_controller) {
            controller_remove_masked(0x4E, 0xFFFF);
            award_scaled_experience(g_current_controller, g_current_controller->field6CC * 2);
            if (field_8011200C < field_800A63FC[stage_id]) {
                child = controller_clone_alloc(0x4E, D_80062908);
                child->args[7] = g_current_controller->field6CC;
                child->args[6] = *(u16 *)((byte *)g_current_controller + 0x6C6);
            }
        }
        g_current_controller->field6CC = 0;
        *(u16 *)((byte *)g_current_controller + 0x6C6) = 0;
        g_current_controller->field6CA = 0;
        g_current_controller->field6C8 = 0;
        action = g_current_controller->action;
        t = action != 0x700;
        if (t && ((action != 0x701) & (action != 0x30F))) {
            g_current_controller->action = 0;
        }
        g_current_controller->field6C2 = 0;
        g_current_controller->actor->flags &= ~0xD0C;
        field_800BF308 = 0;
        actor = g_current_controller->actor;
        if (!(actor->flags & 0x20)) {
            actor->flags |= 0x10;
        }
        g_current_controller->actor->render &= ~0x20;
        g_current_controller->field6BE &= ~0x1E;
    }
}
