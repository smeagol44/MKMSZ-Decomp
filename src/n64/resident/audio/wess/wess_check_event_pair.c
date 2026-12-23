#include "sequence.h"

void wess_check_event_pair(int first, int second, int arg2)
{
    if (wess_has_event(first)) wess_has_event(second);
}
