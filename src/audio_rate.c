int func_8007CCA0(int value, float rate)
{
    return (int)(value * (rate / 1000.0f)) & ~7;
}
