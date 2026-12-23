#include "actors.h"
extern void controller_wait(int ticks);
extern Controller *controller_find_masked(u16 type, u16 mask);

/* Clear +6AC on the first eligible minimum. A set flag also selects the
 * fallback decision table at 800061E0. Class five is outside this scan. */
void mark_nearest_enemy_by_x(void)
{
    Controller *c, *best;
    int best_distance, d, i;
    for (;;) {
        controller_wait(60);
        if (!g_player_controller) continue;
        best_distance = 0x7FFFFFFF;
        best = 0;
        for (i = 0; i < 3; i++) {
            c = controller_find_masked(i + 2, 0xFFFF);
            if (!c) continue;
            c->engage_blocked = 1;
            if (c->field69C & 0x8000) continue;
            if (c->action == 0x610) continue;
            if (c->actor->flags & 0x100) continue;
            d = g_player_controller->actor->x - c->actor->x;
            if (d < 0) d = c->actor->x - g_player_controller->actor->x;
            if (d < best_distance) {
                best_distance = d;
                best = c;
            }
        }
        if (best) best->engage_blocked = 0;
    }
}
