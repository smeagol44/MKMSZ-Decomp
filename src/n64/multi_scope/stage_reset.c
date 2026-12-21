#include "actors.h"
#include "pickup.h"

extern u32 stage_awards;
extern short field_801AE47C, field_802E6E54, field_8009A8A0;
extern short temple_802F1A82, earth_802F5E22;
extern int wind_802F69BC;

extern Pickup temple_records[];
void temple_reset_pickups(void)
{
    int i;
    for (i = 6 * (int)sizeof(Pickup); i >= 0; i -= sizeof(Pickup))
        ((Pickup *)((byte *)temple_records + i))->collected = 0;
    temple_802F1A82 = 0;
}

extern Pickup wind_records[];
void wind_reset_pickups(void)
{
    int i;
    for (i = 8 * (int)sizeof(Pickup); i >= 0; i -= sizeof(Pickup))
        ((Pickup *)((byte *)wind_records + i))->collected = 0;
    wind_802F69BC = 0;
}

extern Pickup water_records[];
void water_reset_pickups(void)
{
    int i;
    for (i = 8 * (int)sizeof(Pickup); i >= 0; i -= sizeof(Pickup))
        ((Pickup *)((byte *)water_records + i))->collected = 0;
}

extern Pickup earth_records[];
void earth_reset_pickups(void)
{
    int i;
    for (i = 22 * (int)sizeof(Pickup); i >= 0; i -= sizeof(Pickup))
        ((Pickup *)((byte *)earth_records + i))->collected = 0;
    stage_awards = 0;
    earth_802F5E22 = 0;
}

extern Pickup prison_records[];
void prison_reset_pickups(void)
{
    int i;
    for (i = 9 * (int)sizeof(Pickup); i >= 0; i -= sizeof(Pickup))
        ((Pickup *)((byte *)prison_records + i))->collected = 0;
    stage_awards = 0;
    field_801AE47C = 0;
    prison_records[2].parameter |= 0x8000;
}

extern Pickup fire_records[];
void fire_reset_pickups(void)
{
    int i;
    for (i = 18 * (int)sizeof(Pickup); i >= 0; i -= sizeof(Pickup))
        ((Pickup *)((byte *)fire_records + i))->collected = 0;
}

extern Pickup bridge_records[];
void bridge_reset_pickups(void)
{
    int i;
    for (i = 9 * (int)sizeof(Pickup); i >= 0; i -= sizeof(Pickup))
        ((Pickup *)((byte *)bridge_records + i))->collected = 0;
}

extern Pickup fortress_records[];
void fortress_reset_pickups(void)
{
    int i;
    for (i = 8 * (int)sizeof(Pickup); i >= 0; i -= sizeof(Pickup))
        ((Pickup *)((byte *)fortress_records + i))->collected = 0;
    stage_awards = 0;
    field_802E6E54 = 0;
    field_8009A8A0 = 1;
    fortress_records[0].parameter |= 0x8000;
    fortress_records[1].parameter |= 0x8000;
    fortress_records[2].parameter |= 0x8000;
}
