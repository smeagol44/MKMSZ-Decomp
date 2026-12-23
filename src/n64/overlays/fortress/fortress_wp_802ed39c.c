#include "actors.h"
extern Actor *encounter_actor;
extern void controller_wait(int ticks);
extern void controller_exit_current(void);

void fortress_push_player_from_boss(void)
{
    int d;
    while (!encounter_actor->z) {
        int limit = 0xC800;
        d = player_actor->x - encounter_actor->x;
        if (d >= 0) {
            if (d < limit) {
                player_actor->previous_x = player_actor->x;
                player_actor->velocity_x = 0;
                player_actor->x += 0xA00;
                goto next;
            }
        }
        if (d <= 0) {
            if (d > -0xC800) {
                player_actor->previous_x = player_actor->x;
                player_actor->velocity_x = 0;
                player_actor->x -= 0xA00;
            }
        }
    next:
        controller_wait(2);
    }
    controller_exit_current();
}
