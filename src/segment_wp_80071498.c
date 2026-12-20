extern float sqrtf(float);

int sqrt_unsigned_via_float(unsigned int x)
{
    return (int)sqrtf((float)x);
}
