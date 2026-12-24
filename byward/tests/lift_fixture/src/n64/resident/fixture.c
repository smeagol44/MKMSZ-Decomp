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

/* Two processes that share one processor. Each keeps its locals across the
 * other's turns, on whatever stack it runs. */
void func_8007CAF8(int *to, int *from);
void func_8007CB84(int *record);
void context_save(int *record);
extern int driver_80001200[12];
extern int worker_80001300[12];

int drive(int turns)
{
    int kept = 1, i;
    for (i = 0; i < turns; i++) {
        kept += kept;
        func_8007CAF8(worker_80001300, driver_80001200);
    }
    return kept;
}

void adder(void)
{
    int step = 5;
    for (;;) {
        counter_80000F00 += step;
        step += 1;
        func_8007CAF8(driver_80001200, worker_80001300);
    }
}

void restarter(void)
{
    counter_80000F00 += 1000;
    worker_80001300[0] = (int)adder;
    func_8007CB84(worker_80001300);
}

void remember(void)
{
    context_save(driver_80001200);
}

/* Each reads a word that this function never set. */
int inherited(int n)
{
    int phase;
    if (n)
        phase = n;
    return phase + 1;
}

int from_stack(int n)
{
    int phase;
    if (n)
        phase = n;
    return phase + 2;
}

int recorded(int n)
{
    int phase;
    if (n)
        phase = n;
    return phase + 3;
}

int unlisted(int n)
{
    int phase;
    if (n)
        phase = n;
    return phase + 4;
}

int publisher(int n)
{
    int i, last = 0;
    for (i = 0; i < n; i++)
        last = opaque() + 1;
    return last;
}

int many(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j)
{
    return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h + 9 * i + 10 * j;
}

int next(void)
{
    return ++counter_80000F00;
}

/* The original evaluates arguments and operands from left to right. */
int ordered(void)
{
    return many(next(), next(), next(), 0, 0, 0, 0, 0, next(), next()) * 100 + next() - 2 * next();
}

int table_jump(int k)
{
    static void *const entries[] = {&&first, &&second};
    goto *entries[k];
first:
    return 11;
second:
    return 22;
}

/* The host's step loop, its retrace and an endless wait. */
void frames(void)
{
    int passes = 0;
    for (;;) {
        passes++;
        counter_80000F00 = passes;
        while (*(volatile int *)&named_global < 2) {}
        named_global = 0;
    }
}

void stuck(void)
{
    while (*(volatile int *)&named_global < 2) {}
}

/* The original's routine is one short for exact multiples of wide divisors. */
int wide_quotient(long long a, long long b)
{
    return (int)(a / b);
}

/* Named in lift_holds.tsv: native code must not reach this body. */
int held(void)
{
    return 5;
}

int asks_held(void)
{
    return held() + 1;
}

/* Reads what an earlier thread left in this word of its stack. */
int old_word(int n)
{
    int phase;
    if (n)
        phase = n;
    return phase + 5;
}

int self_switch(int kept)
{
    func_8007CAF8(driver_80001200, driver_80001200);
    return kept + 1;
}

void fill(int *pair)
{
    pair[1] = pair[0] * 2;
}

/* layouts.tsv says where the original of this one keeps what. */
void stepper(void)
{
    int step = 5, odd;
    int pair[2];
    for (;;) {
        pair[0] = step;
        fill(pair);
        counter_80000F00 += pair[1] - step;
        step += 1;
        odd = step & 1;
        if (step == 8)
            counter_80000F00 += odd;
        func_8007CAF8(driver_80001200, worker_80001300);
    }
}

/* Both can end without a value. The caller of the original finds what the
 * code left in the register. Only the second has a row that says what. */
int unreturned(int n)
{
    if (n)
        return 5;
}

int returns_constant(int n)
{
    if (n)
        return 5;
}
