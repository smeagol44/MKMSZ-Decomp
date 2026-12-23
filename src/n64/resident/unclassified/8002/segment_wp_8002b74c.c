#include "actors.h"
Controller *controller_find_masked(u16 type, u16 mask);
extern int field_802C0FF0;
extern int D_802C19D8;

static inline void show(Controller *c)
{
    c->actor->layer = D_802C19D8;
    c->actor->layer = field_802C0FF0;
    c->actor->draw_priority = 1;
}

static inline void show_player(Controller *c)
{
    if (c && c->rope_attached == 0)
        show(c);
}

void fighter_show_in_front(void)
{
    Controller *c;
    int i;
    if (g_current_controller == g_player_controller) {
        for (i = 0; i < 2; i++) {
            c = controller_find_masked(i + 2, 0xFFFF);
            if (c && c->action != 0x502)
                show(c);
        }
        g_current_controller->actor->layer = field_802C0FF0;
    } else {
        show_player(g_player_controller);
        g_current_controller->actor->layer = field_802C0FF0;
        g_current_controller->actor->draw_priority = 0;
    }
}
