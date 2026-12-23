#include "actors.h"
#include "restart.h"
extern Controller *earth_boss;
extern Actor *encounter_actor;
extern u16 health_by_kind[];
extern short D_802E7DC8;
extern short D_800C25A2;
extern void install_action(Controller *p, Process entry);
extern void finish_earth_encounter(void);

/* The action and facing-dependent X limit can preserve one hit point.
 * Use the current controller to choose restart versus replacement. */
void earth_boss_apply_damage(int amount)
{
    int scaled = amount * (6 - D_802E7DC8) >> 2;
    u16 remaining;
    short limit;
    if (scaled <= 0) scaled = 1;
    remaining = earth_boss->health - scaled;
    earth_boss->health = remaining;
    limit = (short)health_by_kind[encounter_actor->kind] / 3;
    if ((short)remaining < limit) D_800C25A2 = 1;
    if ((short)earth_boss->health <= 0) {
        earth_boss->health = 0;
        if (encounter_actor->render & 0x10) {
            if (encounter_actor->x > 0x220700) goto alive;
        } else {
            if (encounter_actor->x <= 0x1C12FF) goto alive;
        }
        if (earth_boss->action == 0x300) {
        alive:
            earth_boss->health = 1;
            return;
        }
        if (g_current_controller != earth_boss) {
            install_action(earth_boss, finish_earth_encounter);
            return;
        }
        RESUME_WITH_TARGET(finish_earth_encounter);
    }
}
