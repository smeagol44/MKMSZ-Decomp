/* No cartridge input. The typed bridge and the lifted game code on synthetic
 * big-endian actor, controller and trigger records. */
#include "guest.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            fprintf(stderr, "%d: %s\n", __LINE__, #test);                                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

int main(void)
{
    Stage *stage = calloc(1, sizeof(*stage));
    CHECK(stage && machine_open(&stage->machine, &mkmsz_host, &stage->host, sizeof(stage->host)));
    Machine *s = &stage->machine;
    if (setjmp(s->trap)) {
        fprintf(stderr, "%s\n", stage_error(stage));
        return 1;
    }
    s->budget = 100;
    const Word entry = 0x80002000;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    bridge_bind(s);
    lift_bind(s);
    const LiftEntry *lifted = lift_module.entry;
    const unsigned entries = lift_module.entries;
    /* Lifted recovered C, when the build lifted: a resident binding beyond
     * index 32 runs and every Temple-overlay entry declines while the overlay
     * is not loaded. */
    unsigned rotation = entries, overlays = 0;
    for (unsigned k = 0; k < entries; k++) {
        if (!strcmp(lifted[k].name, "transform_install_rotation")) rotation = k;
        if (lifted[k].bank && s->lift.live[k]) {
            ++overlays;
            CHECK(!lift_live(s, k) && !lift_service(s, lifted[k].start));
        }
    }
    if (entries) {
        CHECK(rotation >= 32 && rotation < entries && lift_live(s, rotation) && overlays);
        for (Word i = 0; i < 9; i++)
            put16(s, 0x80004000u + 2 * i, i % 4 ? 0 : 0x1000); /* identity in Q12 */
        s->cpu.r[4] = 0x80004000u;
        s->cpu.r[29] = 0x807c0000u;
        CHECK(lift_service(s, lifted[rotation].start));
        CHECK(word_at(s, 0x80111dbc) == 0x1a9a9 && word_at(s, 0x801114f8) == 0x3f800000u);
        CHECK(half_at(s, 0x802c1768) == 0x1000 && half_at(s, 0x802c176a) == 0);
    }
    Word a = 0x80001000, c = 0x80003000, trigger = 0x80005000;
    put32(s, 0x802c1ac0, c);
    put32(s, 0x802e73dc, a);
    put32(s, c + 0x6e0, a);
    put16(s, c + 0x654, 83);
    put16(s, c + 0x6bc, 0x2000);
    put16(s, entry, 21);
    s->cpu.r[4] = c;
    s->cpu.r[5] = entry;
    CHECK(execute(s, 0x8002e1fc) == RETURN_PC && half_at(s, c + 0x654) == 73 && half_at(s, entry) == 10);
    CHECK(s->cpu.r[2] == 0x4000);
    put16(s, c + 0x6bc, 0);
    put16(s, entry, 74);
    CHECK(execute(s, 0x8002e1fc) == RETURN_PC && half_at(s, c + 0x654) == 0 && s->cpu.r[2] == 0x8000);
    s->bank = TEMPLE_BANK;
    put32(s, a + 0x7c, a + 0x108);
    put16(s, a + 0x10e, 108);
    put32(s, 0x801114f4, trigger);
    put32(s, trigger + 12, 100);
    put32(s, trigger + 16, 10);
    put32(s, trigger + 20, 1);
    s->cpu.r[4] = 0;
    put32(s, a + 0x2c, 50 << 8);
    CHECK(execute(s, 0x802ef5e4) == RETURN_PC && s->cpu.r[2] == 1);
    put32(s, a + 0x2c, 51 << 8);
    CHECK(execute(s, 0x802ef5e4) == RETURN_PC && s->cpu.r[2] == 0);
    CHECK(stage->host.state.projected == 4);
    CHECK(stage_pad(245) == 0 && stage_pad(246) == 0x2004 && !stage_pad(TAPE_LENGTH));
    stage_close(stage);
    return 0;
}
