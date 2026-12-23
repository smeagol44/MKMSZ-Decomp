extern short field_800A63FC[];
extern int player_experience;
extern int field_802C1BA4;
extern unsigned int stage_id;

/* Clamp against the global XP first. Only a clamp replaces the caller's
 * argument. Accumulate each band's contribution in 8-bit fractional units
 * before converting it to the menu strip width and counting thresholds. */
int evaluate_power_tier(int xp)
{
    int tier = 0;
    int threshold = 16;
    int width_fixed = 0;
    int band, width, band_xp, divisor;
    if (stage_id < 10 && field_800A63FC[stage_id] < player_experience) {
        xp = player_experience = field_800A63FC[stage_id];
    }
    band = 0;
    divisor = 5;
    do {
        band_xp = 0xF0 + band * 0x410;
        if (band_xp < xp) {
            width_fixed += (0xF000 + band * 0x41000) / divisor;
            xp -= band_xp;
        } else {
            width_fixed += (xp << 8) / divisor;
            xp = 0;
        }
        band++;
        divisor += 13;
    } while (xp > 0);
    field_802C1BA4 = width_fixed >> 8;
    /* Reuse the divisor variable as the loop index to match GCC allocation. */
    divisor = 0;
    width = width_fixed >> 8;
    for (; divisor < 9; divisor++, threshold += 32) {
        if (threshold >= width) break;
        tier++;
    }
    return tier;
}
