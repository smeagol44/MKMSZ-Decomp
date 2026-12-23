#include "actors.h"
extern void controller_remove_masked(u16 type, u16 mask);

/* Both builds store these four words through incoming s4, with
 * controller-relative offsets. The caller must supply writable storage. */
void throw_store_pair_words(int first, int second, int third, int fourth)
{
    register int *incoming __asm__("$20");
    int *slots;
    __asm__("" : "=r"(incoming));
    slots = incoming + 0x690 / sizeof(int);
    controller_remove_masked(0, 0x8000);
    slots[0] = first;
    slots[3] = second;
    slots[2] = third;
    slots[1] = fourth;
}
