#include "actors.h"
extern int *field_800AF340[];
extern u16 strike_test_contact(int a, u16 b);

u16 strike_test_contact_by_index(Actor *a, u16 index)
{
    return strike_test_contact(field_800AF340[a->field78][index], 0);
}
