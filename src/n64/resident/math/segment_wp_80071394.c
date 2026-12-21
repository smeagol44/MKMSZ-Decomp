extern int field_800A4E30[];

/* Search positive Q12 tangent thresholds. At and beyond the last
 * threshold, even a negative slope returns the positive quarter turn. */
int angle_from_q12_slope(int slope)
{
    int magnitude;
    int i;

    magnitude = slope < 0 ? -slope : slope;
    for (i = 1; i < 0x400; i++) {
        if (magnitude < field_800A4E30[i]) {
            if (slope >= 0)
                return i - 1;
            return 1 - i;
        }
    }
    return 0x400;
}
