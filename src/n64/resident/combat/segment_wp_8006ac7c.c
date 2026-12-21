#include "actors.h"
#include "restart.h"
extern Controller *field_800C11CC;
extern Actor *field_802C1900;
extern u16 field_800A5F54[];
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
    remaining = field_800C11CC->field654 - scaled;
    field_800C11CC->field654 = remaining;
    limit = (short)field_800A5F54[field_802C1900->field78] / 3;
    if ((short)remaining < limit) D_800C25A2 = 1;
    if ((short)field_800C11CC->field654 <= 0) {
        field_800C11CC->field654 = 0;
        if (field_802C1900->render & 0x10) {
            if (field_802C1900->x > 0x220700) goto alive;
        } else {
            if (field_802C1900->x <= 0x1C12FF) goto alive;
        }
        if (field_800C11CC->action == 0x300) {
        alive:
            field_800C11CC->field654 = 1;
            return;
        }
        if (g_current_controller != field_800C11CC) {
            install_action(field_800C11CC, finish_earth_encounter);
            return;
        }
        RESUME_WITH_TARGET(finish_earth_encounter);
    }
}
