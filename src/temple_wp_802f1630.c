#include "actors.h"
extern int field_802F1A74;
extern short field_802F1A7C;
extern int field_802C0CE8;
extern void func_800361E4(void);

void func_802F1630(int arg)
{
    if (field_802F1A74 == 0)
        field_802F1A74 = field_802C0CE8 - 4;
    if (g_player_controller->field6B0 != 0)
        return;
    if (g_player_controller->field6B2 == 0)
        return;
    if (g_player_controller->saved_entry == func_800361E4)
        return;
    if (arg >= -1 && field_802F1A7C < 21) {
        if (field_802C0CE8 - field_802F1A74 < 3)
            field_802F1A7C++;
        else
            field_802F1A7C = 0;
        field_802F1A74 = field_802C0CE8;
        return;
    }
    if (arg < -1)
        arg = -1;
    player_actor->field14 = 0;
    g_player_controller->args[6] = arg;
    g_player_controller->saved_entry = func_800361E4;
    install_action(g_player_controller, func_800361E4);
    field_802F1A7C = 0;
    field_802F1A74 = field_802C0CE8 - 4;
}
