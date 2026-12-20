#include "action_calls.h"
#include "inventory.h"
extern u32 lives;
extern short field_801AE47C;
extern u16 field_802ECCC6, field_800A5FA0;
extern int field_801AF414;
extern void wess_play_event(int);

int use_herbs(void)
{
    Controller *player = g_player_controller;
    /* Truncate to the controller halfword before applying the health cap. */
    u16 value = player->field654 + METER_FULL / 2;
    player->field654 = value;
    if (value > METER_FULL) player->field654 = METER_FULL;
    return CONSUME_ITEM;
}

int use_healer(void)
{
    g_player_controller->field654 = METER_FULL;
    return CONSUME_ITEM;
}

int use_health_urn(void)
{
    Controller *player = g_player_controller;
    player->field654 = METER_FULL;
    player->field656 = METER_FULL;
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
extern u16 field_800C2406;
extern u32 stage_awards;

int use_earth_key_mask_1(void)
{
    if (field_800C2406 & 1) {
        stage_awards |= 1;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_earth_key_mask_2(void)
{
    if (field_800C2406 & 2) {
        stage_awards |= 2;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_earth_key_mask_4(void)
{
    if (field_800C2406 & 4) {
        stage_awards |= 4;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_wind_key_mask_1(void)
{
    if (field_800C2406 & 1) {
        stage_awards |= 1;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_wind_key_mask_2(void)
{
    if (field_800C2406 & 2) {
        stage_awards |= 2;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_wind_key_mask_4(void)
{
    if (field_800C2406 & 4) {
        stage_awards |= 4;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_water_key_mask_1(void)
{
    if (field_800C2406 & 1) {
        stage_awards |= 1;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_water_key_mask_2(void)
{
    if (field_800C2406 & 2) {
        stage_awards |= 2;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_water_key_mask_4(void)
{
    if (field_800C2406 & 4) {
        stage_awards |= 4;
        wess_play_event(field_801AF414);
    }
    return KEEP_ITEM;
}

int use_strength_urn(void)
{
    field_801AE47C++;
    field_802ECCC6 |= ITEM_USE_STRENGTH;
    field_800A5FA0 |= ITEM_USE_STRENGTH;
    wess_play_event(field_801AF414);
    return KEEP_ITEM;
}

int use_formula(void)
{
    field_802ECCC6 |= ITEM_USE_FORMULA;
    field_800A5FA0 |= ITEM_USE_FORMULA;
    g_player_controller->field6BC |= PLAYER_FORMULA;
    return CONSUME_ITEM;
}

int use_shield(void)
{
    field_802ECCC6 |= ITEM_USE_SHIELD;
    field_800A5FA0 |= ITEM_USE_SHIELD;
    g_player_controller->field6BC |= PLAYER_SHIELD;
    return CONSUME_ITEM;
}
