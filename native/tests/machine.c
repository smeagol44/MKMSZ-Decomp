/* No cartridge input. Hand-written instruction cases for the compatibility
 * boundary and synthetic big-endian actor/controller/trigger records. */
#include "lift_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            fprintf(stderr, "%d: %s\n", __LINE__, #test);                                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

static bool trapped(Stage *s, Word entry)
{
    if (setjmp(s->trap)) return true;
    execute(s, entry);
    return false;
}

int main(void)
{
    Stage *s = calloc(1, sizeof(*s));
    CHECK(s);
    s->ram = calloc(1, RAM_SIZE);
    CHECK(s->ram);
    if (setjmp(s->trap)) {
        fprintf(stderr, "%s\n", stage_error(s));
        return 1;
    }
    s->budget = 100;
    Word entry = 0x80002000;
    const Word code[] = {0x24020003,             /* v0 = 3 */
                         0x10420002,             /* taken */
                         0x24420001,             /* delay */
                         0x24420010,             /* skipped */
                         0x50020001,             /* beql zero,v0: annul */
                         0x24420010, 0x03e00008, /* jr ra */
                         0x24420002};
    for (unsigned i = 0; i < sizeof(code) / sizeof(code[0]); i++)
        put32(s, entry + 4 * i, code[i]);
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    CHECK(execute(s, entry) == RETURN_PC && s->cpu.r[2] == 6);
    CHECK(word_at(s, 0xa0002000) == code[0]);
    CHECK(trapped(s, entry + 1));
    put32(s, entry, 0xffffffff);
    CHECK(trapped(s, entry));
    s->budget = 0;
    CHECK(trapped(s, entry + 4));
    s->budget = 100;
    bind_projections(s);
    /* Lifted recovered C, when the build lifted: a resident binding beyond
     * index 32 runs and every Temple-overlay entry declines while the overlay
     * is not loaded. */
    unsigned rotation = lift_count_total, overlays = 0;
    for (unsigned k = 0; k < lift_count_total; k++) {
        if (!strcmp(lift_table[k].name, "transform_install_rotation")) rotation = k;
        if (lift_table[k].overlay && s->lift.live[k]) {
            ++overlays;
            CHECK(!lift_live(s, k) && !lift_service(s, lift_table[k].start));
        }
    }
    if (lift_count_total) {
        CHECK(rotation >= 32 && rotation < lift_count_total && lift_live(s, rotation) && overlays);
        for (Word i = 0; i < 9; i++)
            put16(s, 0x80004000u + 2 * i, i % 4 ? 0 : 0x1000); /* identity in Q12 */
        s->cpu.r[4] = 0x80004000u;
        s->cpu.r[29] = 0x807c0000u;
        CHECK(lift_service(s, lift_table[rotation].start));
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
    s->temple_loaded = true;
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
    CHECK(s->state.projected == 4);
    CHECK(stage_pad(245) == 0 && stage_pad(246) == 0x2004 && !stage_pad(TAPE_LENGTH));
    stage_close(s);
    return 0;
}
