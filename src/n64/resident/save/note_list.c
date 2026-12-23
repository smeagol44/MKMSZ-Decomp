/* Controller Pak note list and password display. */
#include "actors.h"

extern int D_800B9BE4[];
extern byte field_800AF304[];
typedef struct { byte pad0[0xA]; signed char ext; byte padB[3]; signed char name[16]; } NameRec;

int save_find_free_slot(void)
{
    int i;
    for (i = 0; i < 14; i++) {
        if (D_800B9BE4[i] != 0)
            return i;
    }
    return -1;
}

int note_step_selection(int start, int step, int *tbl)
{
    int i;
    for (i = start + step; i >= 0 && i < 16; i += step)
    {
        if (tbl[i] == 0)
            return i;
    }
    if (i >= 16)
        return 16;
    return start;
}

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
