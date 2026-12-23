#include "actors.h"
extern u16 field_802C19CE;
extern int field_8009A644[];
void enemy_apply_kind_traits(void)
{
    g_current_controller->control_flags &= ~1;
    field_802C19CE = 2;
    g_current_controller->trait_flags |= field_8009A644[g_current_controller->actor->kind];
}
