/* Media-free check of native/lift/lift.py on synthetic recovered C
 * (tests/lift_fixture): O32 layout, bit fields, conversions, shifts, guest
 * frames, inlined helpers, structure copies, traps, indices beyond 32,
 * overlay gating and the comparison mode, including negative controls
 * against hand-written original instructions run by the real interpreter. */
#include "lifted.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            fprintf(stderr, "%d: %s\n", __LINE__, #test);                                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

enum { PLAY = 0x80000400u };

/* The stage's service boundary, reduced to lifted entries and one sound
 * service at PLAY that reports (event a0, level a1) like sound.c. */
bool service(Stage *s, Word pc)
{
    if (s->hooks[(pc - 0x80000000u) / 4] == LIFT_HOOK) return lift_service(s, pc);
    if (pc != PLAY) return false;
    Sound e = {0};
    e.kind = SOUND_PLAY;
    e.event = (int)s->cpu.r[4];
    e.params.level = (uint8_t)s->cpu.r[5];
    /* Like sound.c's constructors: run on the private stack. */
    Registers saved = s->cpu;
    s->in_sound = true;
    s->cpu.r[29] = SOUND_STACK - 16;
    put32(s, SOUND_STACK - 8, s->cpu.r[5]);
    s->in_sound = false;
    s->cpu = saved;
    lift_sound(s, &e);
    return true;
}

static unsigned events;
static void listen(void *context, const Sound *e)
{
    (void)context;
    events += e->kind == SOUND_PLAY && e->event == 6;
}

static void code(Stage *s, Word at, const Word *words, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
        put32(s, at + 4 * i, words[i]);
}

/* One compared call from the interpreter; returns its mismatch count. */
static unsigned long long compared(Stage *s, Word pc)
{
    s->lift.mismatches = 0;
    s->lift.first_mismatch[0] = 0;
    if (setjmp(s->trap)) return ~0ull;
    s->cpu.r[29] = 0x807c0000u;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    if (!lift_service(s, pc)) return ~0ull;
    return s->lift.mismatches;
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
        CHECK(lift_table[k - 1].start <= lift_table[k].start);
    CHECK(lift_count_total == 36); /* opaque reads a register: interpreted */
    s->hooks[(PLAY - 0x80000000u) / 4] = 1;
    s->budget = 1000000;
    s->sink = listen;
    lift_bind(s);
    StageLift summary = stage_lift(s);
    CHECK(summary.live == 36 && s->hooks[0x300 / 4] == 0 && s->hooks[0x100 / 4] == LIFT_HOOK);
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

    /* A resident binding beyond index 32 dispatches; the Temple-overlay
     * entry declines while the overlay is not loaded. */
    StageLiftFunction fn;
    CHECK(stage_lift_function(s, 33, &fn) && fn.live && fn.start == 0x80000670u);
    CHECK(call(s, 0x80000670u) == 23);
    CHECK(stage_lift_function(s, 34, &fn) && fn.live && fn.start == 0x802f0000u);
    s->overlay = 0;
    CHECK(!lift_live(s, 34) && call(s, 0x802f0000u) == 0xbadu);
    s->overlay = 0xa0;
    CHECK(lift_live(s, 34) && call(s, 0x802f0000u) == 77);

    s->overlay = 0xa2;
    CHECK(!lift_live(s, 34) && lift_live(s, 35) && call(s, 0x802f0000u) == 88);
    s->overlay = 0x9c;
    CHECK(call(s, 0x802f0000u) == 0xbadu);
    s->overlay = 0xa0;
    CHECK(call(s, 0x802f0000u) == 77);

    /* A native call into the interpreter: cue calls the sound service. */
    events = 0;
    CHECK(call(s, 0x80000380u) != 0xdeadbeefu && events == 1);

    /* Comparison mode against hand-written originals. */
    s->lift.verify = true;
    const Word load[] = {0x3c088000u, 0x8d020e00u, 0x03e00008u, 0};             /* v0 = named_global */
    const Word extra[] = {0x3c088000u, 0x8d020e00u, 0xad020e04u, 0x03e00008u, 0}; /* also stores it */
    const Word dead[] = {0x3c088000u, 0xafa0fff8u, 0x8d020e00u, 0x03e00008u, 0}; /* stores below sp */
    code(s, 0x80000340u, load, 4);
    CHECK(compared(s, 0x80000340u) == 0 && s->cpu.r[2] == 1234 && s->lift.compared == 1);
    code(s, 0x80000340u, dead, 5);
    CHECK(compared(s, 0x80000340u) == 0);
    code(s, 0x80000340u, extra, 5);
    CHECK(compared(s, 0x80000340u) == 1 && strstr(s->lift.first_mismatch, "byte 80000e06")); /* 1234 */
    const Word cue_as_written[] = {0x27bdffe8u, 0xafbf0014u, 0x24040006u, 0x0c000100u, 0x2405005au,
                                   0x8fbf0014u, 0x03e00008u, 0x27bd0018u};
    events = 0;
    code(s, 0x80000380u, cue_as_written, 8);
    CHECK(compared(s, 0x80000380u) == 0 && events == 1); /* the native run is muted */
    Word louder[8];
    memcpy(louder, cue_as_written, sizeof(louder));
    louder[4] = 0x2405005bu; /* level 91: only the sound parameters differ */
    code(s, 0x80000380u, louder, 8);
    CHECK(compared(s, 0x80000380u) == 1 && strstr(s->lift.first_mismatch, "sound events"));
    /* After the sound stack was used, a write between it and the caller's
     * stack (807b8000) is still compared. */
    const Word far[] = {0x27bdffe8u, 0xafbf0014u, 0x24040006u, 0x0c000100u, 0x2405005au,
                        0x3c08807cu, 0xad008000u, 0x8fbf0014u, 0x03e00008u, 0x27bd0018u};
    code(s, 0x80000380u, far, 10);
    put32(s, 0x807b8000u, 5);
    CHECK(compared(s, 0x80000380u) == 1 && strstr(s->lift.first_mismatch, "byte 807b8003"));
    lift_release(s);
    free(s->ram);
    free(s);
    return 0;
}
