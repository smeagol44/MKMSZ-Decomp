#include "actors.h"
u32 save_checksum(u32 *data) {
    u32 sum = 0;
    u32 saved = data[0x16];
    u32 i;
    data[0x16] = 0;
    for (i = 0; i < 0x200; i++) {
        sum ^= data[i];
    }
    data[0x16] = saved;
    return sum;
}
