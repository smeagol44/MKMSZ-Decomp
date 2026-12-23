#include "actors.h"
#include "stage_fall.h"
extern u16 D_802F26CC;
extern short D_802F26CE;

void prison_check_fall_trigger(int mode)
{
    if (D_802F26CC == 0)
        D_802F26CC = field_802C0CE8 - 4;
    if (g_player_controller->rope_attached != 0)
        return;
    if (g_player_controller->airborne_ticks == 0)
        return;
    if (g_player_controller->saved_entry == player_fall_transition)
        return;
    if (mode >= FALL_ALTERNATE_MODE && D_802F26CE < FALL_SHORT_STREAK) {
        if (field_802C0CE8 - D_802F26CC < FALL_STREAK_GAP)
            D_802F26CE++;
        else
            D_802F26CE = 0;
        D_802F26CC = field_802C0CE8;
        return;
    }
    if (mode < FALL_ALTERNATE_MODE)
        mode = FALL_ALTERNATE_MODE;
    player_actor->velocity_x = 0;
    g_player_controller->args[6] = mode;
    g_player_controller->saved_entry = player_fall_transition;
    install_action(g_player_controller, player_fall_transition);
    D_802F26CE = 0;
    D_802F26CC = field_802C0CE8 - 4;
}
