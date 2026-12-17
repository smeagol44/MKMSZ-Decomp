#include "actors.h"
extern void *func_80070710(void *, int, int);
extern u32 func_8003C748(u32 *);
void func_8003C780(u32 *data)
{
    int i;
    u32 one;
    func_80070710(data, 0, 0x800);
    data[0] = 0;
    one = 1;
    for (i = 13; i >= 0; i--) data[i + 1] = one;
    data[22] = func_8003C748(data);
}
