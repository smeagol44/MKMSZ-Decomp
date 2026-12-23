#include "actors.h"
extern int *strike_lists_by_kind[];
extern u16 strike_query(int a, u16 b);

u16 strike_test_contact_by_index(Actor *a, u16 index)
{
    return strike_query(strike_lists_by_kind[a->kind][index], 0);
}
