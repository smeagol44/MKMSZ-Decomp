/* Multiplies a value by two to the given power. Zero returns the value as it
 * is. The power is a plain integer shift, so only 0 to 30 give that result.
 * No caller was found. _frexpf before it does the opposite. */
double _ldexpf(double value, int exponent)
{
    if (exponent)
        value *= 1 << exponent;
    return value;
}
