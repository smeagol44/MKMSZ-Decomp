#include "actors.h"
#include "inventory.h"
extern void gameplay_sfx_wrapper(int, int, int);
extern unsigned int lives;

void pickup_potion(void)
{
    inventory_insert(ITEM_POTION);
    gameplay_sfx_wrapper(PICKUP_SFX, 0, 0x40);
}

void pickup_shield(void)
{
    inventory_insert(ITEM_SHIELD);
    gameplay_sfx_wrapper(PICKUP_SFX, 0, 0x40);
}

void pickup_eye(void)
{
    inventory_insert(ITEM_EYE);
    gameplay_sfx_wrapper(PICKUP_SFX, 0, 0x40);
}

void pickup_formula(void)
{
    inventory_insert(ITEM_FORMULA);
    gameplay_sfx_wrapper(PICKUP_SFX, 0, 0x40);
}

void pickup_herbs(void)
{
    inventory_insert(ITEM_HERBS);
    gameplay_sfx_wrapper(PICKUP_SFX, 0, 0x40);
}

void pickup_health_urn(void)
{
    inventory_insert(ITEM_HEALTH_URN);
    gameplay_sfx_wrapper(PICKUP_SFX, 0, 0x40);
}

void pickup_extra_life(void)
{
    lives++;
    gameplay_sfx_wrapper(PICKUP_SFX, 0, 0x40);
}

void pickup_mana(void)
{
    g_player_controller->field656 = METER_FULL;
    gameplay_sfx_wrapper(PICKUP_SFX, 0, 0x40);
}
