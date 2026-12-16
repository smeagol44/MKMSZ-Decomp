#include "actors.h"

/* Only the observed offsets and 0xB8 row stride are established. */
typedef struct {
    short field0;
    byte pad2[6];
} Entry8;
typedef struct {
    int field0;
    byte pad4[8];
    int count;
    Entry8 entries[21];
} RowB8;
extern RowB8 *field_800C2568;

int func_8000BA60(int unused, int margin)
{
    Controller *c = g_current_controller;
    RowB8 *row = &field_800C2568[*(short *)((byte *)c + 0x6D2)];
    Actor *actor = c->actor;
    int base = row->field0;
    if (actor->render & 0x10) {
        if ((actor->x >> 8) < base + row->entries[0].field0 + margin)
            return 0;
    } else {
        if (base + row->entries[row->count - 1].field0 - margin < (actor->x >> 8))
            return 0;
    }
    return 1;
}
