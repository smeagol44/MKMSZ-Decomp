#include "actors.h"
typedef struct { byte pad0[0xA]; signed char ext; byte padB[3]; signed char name[16]; byte pad1E[2]; } NameRec;
extern byte field_800B2724[];
extern char field_800AEB30[];
extern char field_800AF2F4[];
extern char field_800AF2F8[];
extern int func_8001CA88(byte *, int, int, int, byte *, int, int);
extern void func_8008E880(char *, char *, int);
extern void func_8007C370(NameRec *rec, byte *out);

void func_8007C180(NameRec *recs, int *used, int value, short *widths, short *xs, short *ys)
{
    char buf[24];
    int i;
    int y;
    NameRec *rec;

    for (i = 0; i < 16; i++) {
        func_8008E880(buf, field_800AF2F4, i + 1);
        y = i * 10 + 35;
        func_8001CA88(buf, 25, y, 1, field_800B2724, 10, 0);
        if (used[i] == 0) {
            rec = &recs[i];
            xs[i] = 45;
            ys[i] = y;
            func_8007C370(rec, buf);
            widths[i] = func_8001CA88(buf, xs[i], ys[i], 1, field_800B2724, 10, 0);
            func_8008E880(buf, field_800AEB30, *(u32 *)rec >> 8);
            func_8001CA88(buf, 270, ys[i], 1, field_800B2724, 10, 1);
        }
    }
    func_8001CA88(field_800AF2F8, 175, 200, 1, field_800B2724, 10, 0);
    func_8008E880(buf, field_800AEB30, value >> 8);
    func_8001CA88(buf, 250, 200, 1, field_800B2724, 10, 0);
}
