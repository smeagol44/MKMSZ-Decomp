#include "actors.h"
extern int *field_800AF340[];
extern u16 strike_query(int a, u16 b);

u16 strike_test_contact_by_index(Actor *a, u16 index)
{
    return strike_query(field_800AF340[a->kind][index], 0);
}
