#include "actors.h"
extern volatile u32 field_802C0CE8;
void input_append_history(int id, u32 *buf) {
    u32 n = buf[0];
    buf[n] = (id << 16) | (field_802C0CE8 & 0xFFFF);
    n++;
    if (n >= 23) n = 1;
    buf[0] = n;
}
