#include "trigger_switch.h"

/* Floor records and signed endpoint offsets also appear in 8004B71C.
 * Keep address arithmetic in guest words, including the count - 1 case. */
int enemy_floor_ahead(int unused, int margin)
{
    register int offset __asm__("$7") = margin;
    register Controller *c __asm__("$4") = g_current_controller;
    Actor *a = c->actor;
    register u32 table __asm__("$5") = (u32)scene_floors;
    register int index __asm__("$3") = c->floor_index;
    u32 floor = index * 0xB8 + table;
    register u32 base __asm__("$4") = *(u32 *)floor;
    register int crossed __asm__("$2");

    if (a->render & 0x10) {
        base = base + *(short *)(floor + 0x10) + (u32)offset;
        crossed = (a->x >> 8) < (int)base;
    } else {
        u32 last = floor + (*(u32 *)(floor + 0xC) - 1) * 8;
        base = base + *(short *)(last + 0x10) - (u32)offset;
        crossed = (int)base < (a->x >> 8);
    }
    if (!crossed) {
        __asm__ __volatile__("");
        return 1;
    }
    return 0;
}
