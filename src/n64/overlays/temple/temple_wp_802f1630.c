#include "actors.h"
#include "stage_fall.h"
extern int field_802F1A74;
extern short field_802F1A7C;

void temple_check_fall_trigger(int mode)
{
    if (field_802F1A74 == 0)
        field_802F1A74 = field_802C0CE8 - 4;
    if (g_player_controller->rope_attached != 0)
        return;
    if (g_player_controller->airborne_ticks == 0)
        return;
    if (g_player_controller->saved_entry == player_fall_transition)
        return;
    if (mode >= FALL_ALTERNATE_MODE && field_802F1A7C < FALL_LONG_STREAK) {
        if (field_802C0CE8 - field_802F1A74 < FALL_STREAK_GAP)
            field_802F1A7C++;
        else
            field_802F1A7C = 0;
        field_802F1A74 = field_802C0CE8;
        return;
    }
    if (mode < FALL_ALTERNATE_MODE)
        mode = FALL_ALTERNATE_MODE;
    player_actor->velocity_x = 0;
    g_player_controller->args[6] = mode;
    g_player_controller->saved_entry = player_fall_transition;
    install_action(g_player_controller, player_fall_transition);
    field_802F1A7C = 0;
    field_802F1A74 = field_802C0CE8 - 4;
}
