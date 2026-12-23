/* Multiplies a value by two to the given power. Zero returns the value as it
 * is. The power is a plain integer shift, so only 0 to 30 give that result.
 * No caller was found. synth_split_exponent before it does the opposite. */
double synth_scale_by_power(double value, int exponent)
{
    if (exponent)
        value *= 1 << exponent;
    return value;
}
