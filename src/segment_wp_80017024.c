#include "actors.h"
extern Controller *controller_find_masked(u16 type, u16 mask);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern int stage_id;
extern int field_8009A9C8;
extern byte field_800BF2E4;
extern short field_800EEB7C;
extern int field_800EEC1C;
extern short field_802C1A04;
extern short field_802C1A8C;
extern short field_802ECE18;
extern short scheduler_mode;

/* A separate class 0x75 clone owns this transition. A loader may have
 * finished allocating the player and HUD without ever reaching mode 7. */
void stage_enable_gameplay(void)
{
    field_802ECE18 = 7;
    controller_wait(8);
    while (controller_find_masked(0x101, 0xFFFF))
        controller_wait(2);
    while (field_8009A9C8 > 0)
        controller_wait(2);
    if ((stage_id == 0 && field_802C1A8C) || (stage_id == 4 && field_800EEB7C))
        field_800EEC1C = 1;
    else
        field_800EEC1C = 0;
    field_802C1A04 = 1;
    field_800BF2E4 = 0;
    field_802ECE18 = 2;
    scheduler_mode = 0;
    controller_exit_current();
}
