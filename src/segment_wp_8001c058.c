#include "texture_table.h"
#include "resource_calls.h"
extern short field_802E83FC[];
void func_8001C058(int a0, int a1, short a2, short a3, int low, int mid, int high)
{
    func_8001BF70(a0, (short)a1, a2, a3);
    field_802E83FC[a3 * 8] = 2;
}
