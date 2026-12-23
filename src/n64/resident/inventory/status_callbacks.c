#include "action_calls.h"
#include "inventory.h"
extern u32 lives;
extern short field_801AE47C;
extern u16 items_to_consume, active_items;
extern int field_801AF414;
extern void wess_play_event(int);

int use_herbs(void)
{
    Controller *player = g_player_controller;
    /* Truncate to the controller halfword before applying the health cap. */
    u16 value = player->health + METER_FULL / 2;
    player->health = value;
    if (value > METER_FULL) player->health = METER_FULL;
    return CONSUME_ITEM;
}

int use_healer(void)
{
    g_player_controller->health = METER_FULL;
    return CONSUME_ITEM;
}

int use_health_urn(void)
{
    Controller *player = g_player_controller;
    player->health = METER_FULL;
    player->mana = METER_FULL;
    player->field658 = METER_FULL;
    return CONSUME_ITEM;
}

int use_extra_life_urn(void)
{
    lives++;
    return CONSUME_ITEM;
}

/* The three groups have distinct use-table entries. Each gate bit at
 * 800C2406 controls the corresponding stage bit. Wind IDs 14/15/16
 * select masks 1/4/2, unlike the sequential Earth and Water tables. */
extern u16 usable_key_mask;
extern u32 stage_awards;

int use_earth_key_mask_1(void)
{
    if (usable_key_mask & 1) {
        stage_awards |= 1;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_earth_key_mask_2(void)
{
    if (usable_key_mask & 2) {
        stage_awards |= 2;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_earth_key_mask_4(void)
{
    if (usable_key_mask & 4) {
        stage_awards |= 4;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_wind_key_mask_1(void)
{
    if (usable_key_mask & 1) {
        stage_awards |= 1;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_wind_key_mask_2(void)
{
    if (usable_key_mask & 2) {
        stage_awards |= 2;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_wind_key_mask_4(void)
{
    if (usable_key_mask & 4) {
        stage_awards |= 4;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_water_key_mask_1(void)
{
    if (usable_key_mask & 1) {
        stage_awards |= 1;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_water_key_mask_2(void)
{
    if (usable_key_mask & 2) {
        stage_awards |= 2;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_water_key_mask_4(void)
{
    if (usable_key_mask & 4) {
        stage_awards |= 4;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_strength_urn(void)
{
    field_801AE47C++;
    items_to_consume |= ITEM_USE_STRENGTH;
    active_items |= ITEM_USE_STRENGTH;
    wess_play_event(field_801AF414);
    return KEEP_ITEM;
}

int use_formula(void)
{
    items_to_consume |= ITEM_USE_FORMULA;
    active_items |= ITEM_USE_FORMULA;
    g_player_controller->trait_flags |= PLAYER_FORMULA;
    return CONSUME_ITEM;
}

int use_shield(void)
{
    items_to_consume |= ITEM_USE_SHIELD;
    active_items |= ITEM_USE_SHIELD;
    g_player_controller->trait_flags |= PLAYER_SHIELD;
    return CONSUME_ITEM;
}
