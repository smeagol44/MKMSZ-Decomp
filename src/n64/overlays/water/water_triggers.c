#include "action_calls.h"

extern u32 stage_awards;
extern u32 field_802F2E64;

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void water_store_awards(void)
{
    field_802F2E64 = stage_awards;
}
