/* The game's 64-bit division support, which was written in assembly. These
 * are C equivalents for native execution, not matching source. The lifter turns
 * every 64-bit division into lift_udiv64 and its relatives, which repeat what
 * the routine does, so that these entries and divisions inside recovered C
 * share one implementation. The comparison mode holds them to the original
 * instructions like any recovered function. */
typedef unsigned long long u64;
typedef long long s64;

u64 func_80098210(u64 a, u64 b)
{
    return a / b;
}

u64 func_80098230(u64 a, u64 b)
{
    return a % b;
}

s64 func_800980A0(s64 a, s64 b)
{
    return a / b;
}

s64 func_80098150(s64 a, s64 b)
{
    return a % b;
}
