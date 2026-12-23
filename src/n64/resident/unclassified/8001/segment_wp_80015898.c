#include "actors.h"
extern volatile u32 game_clock;
void input_append_history(int id, u32 *buf) {
    u32 n = buf[0];
    buf[n] = (id << 16) | (game_clock & 0xFFFF);
    n++;
    if (n >= 23) n = 1;
    buf[0] = n;
}
