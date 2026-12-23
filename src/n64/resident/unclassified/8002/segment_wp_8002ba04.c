#include "actors.h"
extern void critical_enter_stub(void);
extern void critical_leave_stub(void);
typedef struct Strike Strike;
extern u16 strike_test_volumes(Strike *hit, u16 query);
extern void gameplay_sfx_wrapper(int, int, int);
extern int earth_boss_active;
extern int prison_bridge_boss_active;
extern byte bridge_boss_active;
extern short field_8010BCE8;
extern u16 field_80111EA6;
u16 strike_query(int a, u16 b)
{
    field_8010BCE8 = -1;
    if (earth_boss_active || prison_bridge_boss_active || bridge_boss_active)
        return field_80111EA6 = strike_test_volumes((Strike *)a, b);
    critical_enter_stub();
    critical_leave_stub();
    field_80111EA6 = strike_test_volumes((Strike *)a, b);
    critical_enter_stub();
    critical_leave_stub();
    if (field_8010BCE8 >= 0) gameplay_sfx_wrapper(field_8010BCE8, 0, 0x40);
    return field_80111EA6;
}
