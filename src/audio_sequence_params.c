#include "track_params.h"

extern void func_8007EF50(int id, int arg);

/* The IDO sequence launcher takes the address as an o32 argument word.
 * Only flagged fields are read during track setup. */
void func_80064970(int id, int level, int field5)
{
    TrackParams params;
    params.flags = 3;
    params.level = level;
    params.field5 = field5;
    func_8007EF50(id, (int)&params);
}

void func_800649A0(int id, int level, int field5)
{
    TrackParams params;
    params.flags = 0x103;
    params.level = level;
    params.field5 = field5;
    params.fieldB = 0x7F;
    func_8007EF50(id, (int)&params);
}
