#include "save_buffer.h"
#include "actors.h"

extern int func_8008E880(char *, char *, ...);
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern byte field_800B2724[];
extern char field_800AECB4[], field_800AECBC[], field_800AECC4[], field_800AECCC[];
extern char field_800AECD4[], field_800AECDC[], field_800AECE4[], field_800AECEC[];

#define SAVE field_800B9BE0.fields
#define RECORD SAVE.records[slot]

int save_draw_list(short *width, short *x, short *y, short *ids)
{
    char label[16];
    int ceiling, count, slot;
    int i, latest;
    register char *name __asm__("$19");

    /* Keep the ID vector in s6 across the incoming s3 capture. The
     * formatter receives the last label for an unknown stage, or the
     * caller's s3 if no stage has supplied one yet. */
    register short *saved __asm__("$22") = ids;
    /* Both bounds are strict. The first slot wins ties and all other
     * records with its sequence number disappear on the next scan. */
    ceiling = 10000000;
    count = 0;
    __asm__("" : "=r"(name) : "r"(saved) : "memory");
    for (;;) {
        latest = -1;
        for (i = 0; i < 14; i++) {
            if (!SAVE.available[i] && latest < SAVE.records[i].sequence
                    && SAVE.records[i].sequence < ceiling) {
                slot = i;
                latest = RECORD.sequence;
            }
        }
        if (latest == -1)
            return count;

        switch (RECORD.stage) {
        case 1: name = field_800AECB4; break;
        case 3: name = field_800AECBC; break;
        case 4: name = field_800AECC4; break;
        case 2: name = field_800AECCC; break;
        case 5: name = field_800AECD4; break;
        case 8: name = field_800AECDC; break;
        case 9: name = field_800AECE4; break;
        }
        func_8008E880(label, field_800AECEC, name, RECORD.stageSequence % 100);
        ids[count] = slot;
        if (count < 7) {
            x[count] = 32;
            y[count] = 55 + 19 * (count % 7);
            width[count] = glyph_draw_aligned_text((byte *)label, x[count], y[count], 1, field_800B2724, 10, 0);
        } else {
            x[count] = 288;
            y[count] = 55 + 19 * (count % 7);
            width[count] = glyph_draw_aligned_text((byte *)label, x[count], y[count], 1, field_800B2724, 10, 2);
            x[count] -= width[count];
        }
        count++;
        ceiling = latest;
    }
}
