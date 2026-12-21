extern int angle_from_q12_slope(int);

/* Direction in 4096 units per turn. The second axis is inverted and
 * the fourth quadrant can produce a negative result. Form the Q12
 * numerator modulo one word before the stock signed division. */
int angle_from_inverted_y(int x, int y)
{
    if (x == 0) {
        if (y == 0)
            return 0;
        return (y > 0) ? 0xC00 : 0x400;
    }
    if (x < 0)
        return angle_from_q12_slope((int)(-(unsigned)y << 12) / x) + 0x800;
    return angle_from_q12_slope((int)(-(unsigned)y << 12) / x);
}
