#include "actors.h"
extern void *fill_bytes_signed_count(void *, int, int);
extern u32 func_8003C748(u32 *);
void func_8003C780(u32 *data)
{
    int i;
    u32 one;
    fill_bytes_signed_count(data, 0, 0x800);
    data[0] = 0;
    one = 1;
    for (i = 13; i >= 0; i--) data[i + 1] = one;
    data[22] = func_8003C748(data);
}
