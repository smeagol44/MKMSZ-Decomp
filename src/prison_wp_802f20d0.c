#include "actors.h"
extern u16 D_802F26CC;
extern short D_802F26CE;
extern int field_802C0CE8;
extern void func_800361E4(void);

void func_802F20D0(int arg)
{
    if (D_802F26CC == 0)
        D_802F26CC = field_802C0CE8 - 4;
    if (g_player_controller->field6B0 != 0)
        return;
    if (g_player_controller->field6B2 == 0)
        return;
    if (g_player_controller->saved_entry == func_800361E4)
        return;
    if (arg >= -1 && D_802F26CE < 11) {
        if (field_802C0CE8 - D_802F26CC < 3)
            D_802F26CE++;
        else
            D_802F26CE = 0;
        D_802F26CC = field_802C0CE8;
        return;
    }
    if (arg < -1)
        arg = -1;
    player_actor->field14 = 0;
    g_player_controller->args[6] = arg;
    g_player_controller->saved_entry = func_800361E4;
    install_action(g_player_controller, func_800361E4);
    D_802F26CE = 0;
    D_802F26CC = field_802C0CE8 - 4;
}
