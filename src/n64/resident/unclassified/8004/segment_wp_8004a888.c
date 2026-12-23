#include "actors.h"
extern u32 field_802C0CF8[], field_801AF3B0[], field_800EEBC0[], field_802C0C20[];
extern u16 field_800BF2EC, field_800BF2EE;
extern volatile u32 field_802C0CE8;
u32 input_history_step_back(u32 *index, u32 *table);
static inline int run(u16 *seq, u32 *table, u32 index, u16 limit, u16 frame, u16 last)
{
    u16 want;
    for (;;) {
        want = *seq++;
        if (!want) {
            if ((u32)(frame - last) > limit) return 0x4000;
            return 0x8000;
        }
        last = input_history_step_back(&index, table) >> 16 ? 0 : 0;
    }
}
int combo_match_side_input(u16 who, u16 mask, u16 *seq)
{
    u32 frame = field_802C0CE8;
    u32 last = 0;
    u32 f2 = frame;
    u16 limit;
    u32 want;
    u32 index;
    u32 *table;
    volatile u16 *b; volatile u16 *c;
    if (!who) {
        if (((b = &field_800BF2EE), *b & 0xFC) & ~mask) return 0x4000;
    } else {
        if (((c = &field_800BF2EC), *c & 0xFC) & ~mask) return 0x4000;
    }
    limit = *seq++;
    if (!limit) return 0x8000;
    if (*seq >= 6) {
        table = !who ? field_802C0C20 : field_800EEBC0;
        index = !who ? field_802C0C20[0] : field_800EEBC0[0];
    } else {
        table = !who ? field_801AF3B0 : field_802C0CF8;
        index = !who ? field_801AF3B0[0] : field_802C0CF8[0];
    }
    for (;;) {
        want = *seq++;
        if (!want) {
            if ((u16)f2 - (u32)(u16)last > limit) return 0x4000;
            return 0x8000;
        }
        last = input_history_step_back(&index, table);
        if (want != last >> 16) break;
    }
    return 0x4000;
}
