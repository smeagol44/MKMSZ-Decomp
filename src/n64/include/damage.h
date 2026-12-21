#ifndef MKMSZ_DAMAGE_H
#define MKMSZ_DAMAGE_H
#include "actors.h"

/* The amount is an in/out value. Keeping it across hits can compound
 * successive reductions or keep a cancelled hit at zero. The status
 * describes the resulting health, not whether damage was inflicted. */
enum { DAMAGE_HP_REMAINING = 0x4000, DAMAGE_HP_DEPLETED = 0x8000 };
extern int controller_apply_damage(Controller *target, u16 *amount);

#endif
