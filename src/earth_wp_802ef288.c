#include "trigger_switch.h"

/* Shared with the resident Earth boss decisions. The slot 6 mechanism
 * moves this floor with the four regions and three solid blocks. */
int earth_player_near_lift_y(void)
{
    int y = player_actor->y >> 8;
    int floor_y = field_800C2568[11].field4;
    return (y - floor_y < 0 ? floor_y - y : y - floor_y) < 100;
}
