#include "inventory.h"
#include "paired_animation.h"
#include "damage.h"
extern int D_8009F740;
int controller_apply_damage(Controller *c, u16 *damage)
{
    Actor *a = c->actor;
    if (D_8009F740 != 0 && c == g_player_controller)
        *damage = 0;
    if (c->action == ACTION_HELD)
        *damage = 0;
    if (a->flags & 0x800)
        *damage >>= 1;
    if (c->trait_flags & PLAYER_FORMULA)
        *damage >>= 1;
    if (c->trait_flags & PLAYER_SHIELD)
        *damage = 0;
    if (c->actor->kind == 0x1D)
        *damage = 0;
    /* Keep the halfword wrap before the signed comparison. */
    c->health -= *damage;
    if ((short)c->health <= 0) {
        c->health = 0;
        return DAMAGE_HP_DEPLETED;
    }
    return DAMAGE_HP_REMAINING;
}
