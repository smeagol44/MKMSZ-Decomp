#include "actors.h"
extern u32 second_press_ring[], player_press_ring[], second_direction_ring[], player_direction_ring[];
extern u16 second_pad_buttons, player_buttons;
extern volatile u32 game_clock;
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
    u32 frame = game_clock;
    u32 last = 0;
    u32 f2 = frame;
    u16 limit;
    u32 want;
    u32 index;
    u32 *table;
    volatile u16 *b; volatile u16 *c;
    if (!who) {
        if (((b = &player_buttons), *b & 0xFC) & ~mask) return 0x4000;
    } else {
        if (((c = &second_pad_buttons), *c & 0xFC) & ~mask) return 0x4000;
    }
    limit = *seq++;
    if (!limit) return 0x8000;
    if (*seq >= 6) {
        table = !who ? player_direction_ring : second_direction_ring;
        index = !who ? player_direction_ring[0] : second_direction_ring[0];
    } else {
        table = !who ? player_press_ring : second_press_ring;
        index = !who ? player_press_ring[0] : second_press_ring[0];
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
