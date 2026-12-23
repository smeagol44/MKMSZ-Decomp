/* Media-free check of native/lift/lift.py on synthetic recovered C
 * (tests/lift_fixture): O32 layout, bit fields, conversions, shifts, guest
 * frames, inlined helpers, structure copies and traps. */
#include "lifted.c"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            fprintf(stderr, "%d: %s\n", __LINE__, #test);                                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

void fail(Stage *s, const char *reason, Word detail)
{
    snprintf(s->error, sizeof(s->error), "%s %08x", reason, detail);
    longjmp(s->trap, 1);
}

/* Every fixture call stays native, so the interpreter is never entered. */
Word execute(Stage *s, Word start)
{
    fail(s, "fixture has no interpreter", start);
    return 0;
}

static bool traps(Stage *s, void (*entry)(Stage *))
{
    if (setjmp(s->trap)) return true;
    entry(s);
    return false;
}

static Word call(Stage *s, Word pc)
{
    if (setjmp(s->trap)) return 0xdeadbeefu;
    return lift_service(s, pc) ? s->cpu.r[2] : 0xbadu;
}

int main(void)
{
    Stage *s = calloc(1, sizeof(*s));
    CHECK(s && (s->ram = calloc(1, RAM_SIZE)) != NULL);
    for (unsigned k = 1; k < lift_count_total; k++)
        CHECK(lift_table[k - 1].end <= lift_table[k].start);
    CHECK(lift_count_total == 9); /* opaque reads a register: interpreted */
    lift_bind(s);
    StageLift summary = stage_lift(s);
    CHECK(summary.live == 9 && s->hooks[0x300 / 4] == 0 && s->hooks[0x100 / 4] == LIFT_HOOK);
    s->cpu.r[29] = 0x80100000u;

    /* Bit fields and a signed char in a big-endian record at 80003000. */
    Word r = 0x80003000u;
    put8(s, r, 0xfb);
    put16(s, r + 2, 300);
    put32(s, r + 8, 0x40060000u); /* 2.75 */
    put32(s, r + 12, 0);
    put32(s, r + 20, (5u << 29) | 0x0001ffffu);
    s->cpu.r[4] = r;
    CHECK(call(s, 0x80000140u) == 294);
    CHECK(word_at(s, r + 20) == ((5u << 29) | (6u << 22) | (0x1du << 17) | 0x0001ffffu));

    /* Variable shift counts use the low five bits, like sllv and srav. */
    s->cpu.r[4] = 0x80000001u;
    s->cpu.r[5] = 33;
    s->cpu.r[6] = 33;
    CHECK(call(s, 0x80000180u) == 0xc0000002u);

    /* GCC's float to unsigned conversion; out of range traps. */
    s->cpu.f[12] = bits32(3e9f);
    CHECK(call(s, 0x800001c0u) == 3000000000u);
    s->cpu.f[12] = bits32(-2.0f);
    CHECK(call(s, 0x800001c0u) == 0xfffffffeu);
    s->cpu.f[12] = bits32(5e9f);
    CHECK(call(s, 0x800001c0u) == 0xdeadbeefu);

    /* Pointer difference, a byte through a guest pointer, a global. */
    put32(s, 0x80001000u + 24 + 16, 0x80002000u);
    put8(s, 0x80002002u, 0x7f);
    put32(s, 0x80000f00u, 40);
    CHECK(call(s, 0x80000200u) == 42 && byte_at(s, 0x80002002u) == 0x80);

    /* Address-taken locals in a guest frame, a structure copy and the
     * inlined helper inside a native call. The stack pointer is restored. */
    for (Word i = 0; i < 24; i++)
        put8(s, 0x80001000u + i, i * 7 + 1);
    CHECK(call(s, 0x80000240u) == (Word)-2 && s->cpu.r[29] == 0x80100000u);
    for (Word i = 0; i < 24; i++)
        CHECK(byte_at(s, 0x80001000u + 48 + i) == ((i * 7 + 1) & 0xff));

    s->cpu.r[4] = 0;
    CHECK(call(s, 0x80000280u) == 10);
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000280u) == 21);
    s->cpu.r[4] = 7;
    CHECK(call(s, 0x80000280u) == 21);

    s->cpu.r[4] = 7;
    s->cpu.r[5] = (Word)-2;
    CHECK(call(s, 0x800002c0u) == (Word)-3);
    s->cpu.r[5] = 0;
    CHECK(call(s, 0x800002c0u) == 0xdeadbeefu); /* GCC's break 7 */

    put32(s, 0x80000e00u, 1234);
    CHECK(call(s, 0x80000340u) == 1234);
    CHECK(!traps(s, e_global_uses_global));
    CHECK(stage_lift(s).calls >= 13);
    lift_release(s);
    free(s->ram);
    free(s);
    return 0;
}
