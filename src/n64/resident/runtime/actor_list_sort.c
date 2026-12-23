/* Sorting the actor list. */
#include "action_calls.h"

extern u32 field_800C1334;
extern u32 scene_actors;
extern u32 field_802C16C4;
typedef struct SortNode {
    struct SortNode *next;
    byte pad4[0x2C];
    int y;
    byte pad34[0x28];
    short z;
} SortNode;

void actor_list_sort_pass(SortNode *cur);

void actor_list_sort_all(void)
{
    actor_list_sort_pass((SortNode *)&scene_actors);
    actor_list_sort_pass((SortNode *)&field_800C1334);
    actor_list_sort_pass((SortNode *)&field_802C16C4);
}

void actor_list_sort_pass(SortNode *cur)
{
    SortNode *prev;
    SortNode *next;
    short best = 0x7FFF;
    int besty = 0x7FFFFFFF;
    int unused[1];

    while ((next = cur->next) != 0) {
        if (next->z < best || (next->z == best && next->y <= besty)) {
            best = next->z;
            besty = next->y;
            prev = cur;
            cur = next;
        } else {
            prev->next = next;
            cur->next = next->next;
            prev = next;
            prev->next = cur;
        }
    }
}
