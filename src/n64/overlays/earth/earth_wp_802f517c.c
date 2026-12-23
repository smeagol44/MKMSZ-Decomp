#include "actors.h"
#include "stage_fall.h"
#include "scene_trigger.h"
extern Trigger *scene_trigger;
extern int earth_802F5DD4;
extern short D_802F5E12;

void earth_check_fall_trigger(int mode)
{
    if (earth_802F5DD4 == 0)
        earth_802F5DD4 = field_802C0CE8 - 4;
    if (g_player_controller->rope_attached == 0 && g_player_controller->airborne_ticks != 0 &&
        g_player_controller->saved_entry != player_fall_transition) {
        if (mode >= FALL_ALTERNATE_MODE && D_802F5E12 < FALL_LONG_STREAK) {
            if (field_802C0CE8 - earth_802F5DD4 < FALL_STREAK_GAP)
                D_802F5E12++;
            else
                D_802F5E12 = 0;
            earth_802F5DD4 = field_802C0CE8;
            return;
        }
        if (mode < FALL_ALTERNATE_MODE)
            mode = FALL_ALTERNATE_MODE;
        player_actor->velocity_x = 0;
        g_player_controller->args[6] = mode;
        g_player_controller->saved_entry = player_fall_transition;
        install_action(g_player_controller, player_fall_transition);
        D_802F5E12 = 0;
        earth_802F5DD4 = field_802C0CE8 - 4;
        scene_trigger[13].active = 0;
        scene_trigger[7].active = 0;
    }
}
