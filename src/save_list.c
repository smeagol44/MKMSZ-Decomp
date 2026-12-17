#include "action_calls.h"
#include "save_buffer.h"

extern byte field_800B2724[];
extern int func_8001CA88(byte *, int, int, int, byte *, int, int);
extern int func_8008E880(char *, char *, ...);
extern char field_800AECB4[], field_800AECBC[], field_800AECC4[], field_800AECCC[];
extern char field_800AECD4[], field_800AECDC[], field_800AECE4[], field_800AECEC[];

int func_800786C0(short *widths, short *x, short *y, short *ids)
{
    char text[16];
    int limit = 10000000;
    int count = 0;
    int slot, best, i;
    /* The unhandled stage IDs leave s3 untouched. Preserve its incoming
     * value on the first iteration and the previous label on later ones.
     * The constraints at both ends of the loop emit no instructions. */
    register char *label __asm__("$19");

    for (;;) {
        __asm__("" : "=r"(label));
        best = -1;
        for (i = 0; i < 14; i++) {
            if (field_800B9BE0.fields.used[i] == 0) {
                int value = field_800B9BE0.fields.records[i].f0;
                if (best < value) {
                    if (value < limit) {
                        slot = i;
                        best = value;
                    }
                }
            }
        }
        if (best == -1) return count;
        switch (field_800B9BE0.fields.records[slot].f4) {
        case 1: label = field_800AECB4; break;
        case 3: label = field_800AECBC; break;
        case 4: label = field_800AECC4; break;
        case 2: label = field_800AECCC; break;
        case 5: label = field_800AECD4; break;
        case 8: label = field_800AECDC; break;
        case 9: label = field_800AECE4; break;
        }
        func_8008E880(text, field_800AECEC, label, field_800B9BE0.fields.records[slot].f70 % 100);
        ids[count] = slot;
        if (count < 7) {
            x[count] = 32;
            y[count] = (count % 7) * 19 + 55;
            widths[count] = func_8001CA88((byte *)text, x[count], y[count], 1, field_800B2724, 10, 0);
        } else {
            x[count] = 288;
            y[count] = (count % 7) * 19 + 55;
            widths[count] = func_8001CA88((byte *)text, x[count], y[count], 1, field_800B2724, 10, 2);
            x[count] -= widths[count];
        }
        __asm__("" : : "r"(label));
        count++;
        limit = best;
    }
}
