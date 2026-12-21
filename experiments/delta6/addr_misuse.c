/* Delta VI negative compile test. Each DELTA6_CASE must be rejected by the
 * compiler when the address types are distinct structs, and is accepted
 * silently when they are plain integer typedefs (DELTA6_PLAIN). The runner
 * builds every case both ways. Synthetic only. */
#include <stdint.h>

#ifdef DELTA6_PLAIN
typedef uint32_t TargetAddr;
typedef uint32_t Handle;
#define ADDR(v) (v)
#else
typedef struct { uint32_t v; } TargetAddr;
typedef struct { uint32_t v; } Handle;
#define ADDR(v) { v }
#endif

int probe(void);
int probe(void)
{
    static int object;
    TargetAddr a = ADDR(0x80100040u);
    (void)object; (void)a;
#if DELTA6_CASE == 1
    TargetAddr b = (TargetAddr)(uintptr_t)&object;   /* host pointer as a guest address */
    (void)b;
#elif DELTA6_CASE == 2
    TargetAddr b = a + 4;                            /* arithmetic without the resolver */
    (void)b;
#elif DELTA6_CASE == 3
    Handle h = a;                                    /* a guest address used as a handle */
    (void)h;
#elif DELTA6_CASE == 4
    int i = a;                                       /* a guest address read as an integer */
    return i;
#elif DELTA6_CASE == 5
    return a == (TargetAddr)ADDR(0x80100040u);       /* comparison without a rule */
#endif
    return 0;
}
