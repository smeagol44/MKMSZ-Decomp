#include "fixture.h"

static int twice(int x)
{
    return x + x;
}

int leaf_sum(short *values, int count)
{
    int total = 0;
    int i;
    for (i = 0; i < count; i++)
        total += values[i];
    return twice(total);
}

int fields(Record *r)
{
    r->mid = r->low + 1;
    r->sbits = -3;
    return r->tag + r->half + (int)r->wide + r->sbits;
}

unsigned shifts(unsigned x, int n, int m)
{
    return (x << n) | ((int)x >> m);
}

unsigned to_unsigned(float f)
{
    return (unsigned)f;
}

int walk(void)
{
    Record *p = &table_80001000[1];
    Record *q = &table_80001000[3];
    int distance = q - p;
    p->bytes[2]++;
    counter_80000F00 += distance;
    return counter_80000F00;
}

int locals(void)
{
    short values[3];
    Record copy;
    values[0] = 1;
    values[1] = 2;
    values[2] = -4;
    copy = table_80001000[0];
    table_80001000[2] = copy;
    return leaf_sum(values, 3);
}

int choose(int k)
{
    switch (k) {
    case 0:
        return 10;
    case 2:
    case 3:
        k += 5;
        /* fallthrough */
    default:
        goto done;
    }
done:
    return k * 3;
}

int quotient(int a, int b)
{
    return a / b;
}

int opaque(void)
{
    register int value __asm__("$16");
    __asm__("" : "=r"(value));
    return value;
}

int uses_global(void)
{
    return named_global;
}

void cue(void)
{
    play(6, 90);
}

/* Enough bindings for live indices beyond 32. */
#define CONSTANT(n) int constant_##n(void) { return n; }
CONSTANT(0) CONSTANT(1) CONSTANT(2) CONSTANT(3) CONSTANT(4) CONSTANT(5) CONSTANT(6) CONSTANT(7)
CONSTANT(8) CONSTANT(9) CONSTANT(10) CONSTANT(11) CONSTANT(12) CONSTANT(13) CONSTANT(14) CONSTANT(15)
CONSTANT(16) CONSTANT(17) CONSTANT(18) CONSTANT(19) CONSTANT(20) CONSTANT(21) CONSTANT(22) CONSTANT(23)
