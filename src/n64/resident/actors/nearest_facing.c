#include "actors.h"
extern Controller controller_sentinel;

/* A tie keeps the earlier controller. No qualifying target also gives 0x8000. */
int nearest_facing(void)
{
    Controller *c = &controller_sentinel;
    int distance = 0x20000;
    int result = 0x8000;

    while (c->next) {
        int type;
        c = c->next;
        for (type = 2; type < 6; type++) {
            if (c->type == type && c->action != 0x502) {
                int player_x = player_actor->x;
                int target_x = c->actor->x;
                int delta = (int)((u32)player_x - target_x);
                if (delta < 0)
                    delta = (int)((u32)target_x - player_x);
                if (delta < distance) {
                    distance = delta;
                    /* Reuse the delta temporary for the expected facing bit.
                     * A separate local changes GCC's register allocation. */
                    delta = target_x < player_x;
                    delta <<= 4;
                    if ((player_actor->render & 0x10) != delta)
                        result = 0x4000;
                    else
                        result = 0x8000;
                }
            }
        }
    }
    return result;
}
