/* Signed 16-bit inputs are extended before the two low-64-bit products.
 * Both divisions call the unsigned helper. */
int func_80083CC4(short rate, short factor, short value)
{
    return (unsigned long long)value * 65536 * factor / 60 / rate;
}
