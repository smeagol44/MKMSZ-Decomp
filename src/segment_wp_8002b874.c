#include "actors.h"
Controller *controller_find_masked(u16 type, u16 mask);
extern int field_802C0FF0;
extern int D_802C19D8;

static inline void hide(Controller *c)
{
    if (c) {
        c->actor->layer = field_802C0FF0;
        c->actor->fieldEC = 0;
    }
}
void func_8002B874(void)
{
    int i;
    if (g_current_controller == g_player_controller) {
        for (i = 0; i < 4; i++)
            hide(controller_find_masked(i + 2, 0xFFFF));
    } else {
        hide(g_player_controller);
    }
    g_current_controller->actor->layer = D_802C19D8;
    g_current_controller->actor->layer = field_802C0FF0;
    g_current_controller->actor->fieldEC = 1;
}
