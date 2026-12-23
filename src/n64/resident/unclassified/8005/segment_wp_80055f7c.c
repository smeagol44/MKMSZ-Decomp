#include "actors.h"
extern u16 field_802C198A[], field_80111C60[];
void enemy_store_opponent_history(Actor *a) {
    if (player_actor != a) g_current_controller->arg0 = (int)field_802C198A;
    else g_current_controller->arg0 = (int)field_80111C60;
}
