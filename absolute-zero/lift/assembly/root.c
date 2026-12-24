/* sqrtf is a bare sqrt.s in the original, with its IEEE rounding. */
float sqrtf(float x)
{
    return __builtin_sqrtf(x);
}
