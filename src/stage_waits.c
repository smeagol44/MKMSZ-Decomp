#include "action_calls.h"
#include "scene_trigger.h"
extern void func_80034578(void), func_80034658(void), pickup_action(void);
extern byte field_8009F988[];
extern int field_800EEC1C, field_80111E0C;
extern Trigger *scene_trigger;

void fortress_802F112C(void)
{
    g_player_controller->request = 0;
    func_8002B05C(g_current_controller->actor, (int)field_8009F988);
    do {
        controller_wait(1);
    } while (g_player_controller->action != 0x303);
    func_80034578();
    func_80034658();
    g_player_controller->request = 0;
    field_800EEC1C = 1;
    func_8002B05C(g_current_controller->actor, (int)field_8009F988);
    install_action(g_player_controller, pickup_action);
    func_80028564();
}

void temple_rearm_trigger_13(void)
{
    do {
        controller_wait(1);
    } while (g_player_controller->field6B2);
    scene_trigger[13].active = 1;
    func_80028564();
}

void earth_wait_to_enable_trigger_9(void)
{
    while (player_actor->y <= 0xF0000) controller_wait(2);
    field_80111E0C = 32;
    scene_trigger[9].active = 1;
    func_80028564();
}
