#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
int combat_any_enemy_has_trait_200(void)
{
    int i;
    Controller *c;
    for (i = 0; i < 4; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c && (c->trait_flags & 0x200)) return 0x8000;
    }
    return 0x4000;
}
