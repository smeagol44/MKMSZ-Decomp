#include "actors.h"
#include "stage_fall.h"
extern u16 D_802F176C;
extern short D_802F176E;

void fortress_check_fall_trigger(int mode)
{
    if (D_802F176C == 0)
        D_802F176C = field_802C0CE8 - 4;
    if (g_player_controller->rope_attached != 0)
        return;
    if (g_player_controller->airborne_ticks == 0)
        return;
    if (g_player_controller->saved_entry == player_fall_transition)
        return;
    if (mode >= FALL_ALTERNATE_MODE && D_802F176E < FALL_SHORT_STREAK) {
        if (field_802C0CE8 - D_802F176C < FALL_STREAK_GAP)
            D_802F176E++;
        else
            D_802F176E = 0;
        D_802F176C = field_802C0CE8;
        return;
    }
    if (mode < FALL_ALTERNATE_MODE)
        mode = FALL_ALTERNATE_MODE;
    player_actor->velocity_x = 0;
    g_player_controller->args[6] = mode;
    g_player_controller->saved_entry = player_fall_transition;
    install_action(g_player_controller, player_fall_transition);
    D_802F176E = 0;
    D_802F176C = field_802C0CE8 - 4;
}
