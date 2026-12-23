#include "actors.h"
Controller *controller_find_masked(u16 type, u16 mask);
extern int field_802C0FF0;
extern int D_802C19D8;

static inline void reset_draw_order(Controller *c)
{
    if (c) {
        c->actor->layer = field_802C0FF0;
        c->actor->draw_priority = 0;
    }
}
void actor_prioritize_current_draw(void)
{
    int i;
    if (g_current_controller == g_player_controller) {
        for (i = 0; i < 4; i++)
            reset_draw_order(controller_find_masked(i + 2, 0xFFFF));
    } else {
        reset_draw_order(g_player_controller);
    }
    g_current_controller->actor->layer = D_802C19D8;
    g_current_controller->actor->layer = field_802C0FF0;
    g_current_controller->actor->draw_priority = 1;
}
