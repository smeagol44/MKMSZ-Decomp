#include "actors.h"
extern int *scene_trigger;
extern int field_802C0CE8, earth_802F5DD4;
extern short D_802F5E12;
extern void func_800361E4(void);

void func_802F517C(int mode)
{
    if (earth_802F5DD4 == 0)
        earth_802F5DD4 = field_802C0CE8 - 4;
    if (g_player_controller->field6B0 == 0 && g_player_controller->field6B2 != 0 &&
        g_player_controller->saved_entry != func_800361E4) {
        if (mode >= -1 && D_802F5E12 < 21) {
            if (field_802C0CE8 - earth_802F5DD4 < 3)
                D_802F5E12++;
            else
                D_802F5E12 = 0;
            earth_802F5DD4 = field_802C0CE8;
            return;
        }
        if (mode < -1)
            mode = -1;
        player_actor->field14 = 0;
        g_player_controller->args[6] = mode;
        g_player_controller->saved_entry = func_800361E4;
        install_action(g_player_controller, func_800361E4);
        D_802F5E12 = 0;
        earth_802F5DD4 = field_802C0CE8 - 4;
        scene_trigger[0x320 / 4] = 0;
        scene_trigger[0x1B8 / 4] = 0;
    }
}
