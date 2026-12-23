#include "action_calls.h"
extern int D_802F2698;
extern int D_802F269C;

void prison_track_player_position(void)
{
    player_actor->x = player_actor->previous_x = D_802F2698;
    player_actor->y = player_actor->previous_y = D_802F269C;
    for (;;) {
        D_802F2698 = player_actor->x;
        D_802F269C = player_actor->y;
        controller_wait(2);
    }
}
