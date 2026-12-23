#include "actors.h"
extern byte field_800AF304[];
typedef struct { byte pad0[0xA]; signed char ext; byte padB[3]; signed char name[16]; } NameRec;

void note_decode_name(NameRec *rec, byte *out)
{
    byte *tbl = field_800AF304;
    int i = 0;
    int n = 0;
    signed char c;
    for (; i < 16; i++) {
        c = rec->name[i];
        if (c == 0)
            break;
        if ((byte)(c - 15) > 50)
            out[n++] = '*';
        else
            out[n++] = tbl[c - 15];
    }
    if (rec->ext) {
        out[n++] = '.';
        if ((byte)(rec->ext - 15) > 50)
            out[n++] = '*';
        else
            out[n++] = tbl[rec->ext - 15];
    }
    out[n] = 0;
}
