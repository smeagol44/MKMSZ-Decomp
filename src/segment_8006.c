/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern void wess_play_event(int id);
extern void func_8006C27C(int amount);
extern void func_8006CD58(void);
extern short field_800C11BE;

void func_80064950(int arg0)
{
    wess_play_event(arg0);
}

void func_8006CD24(void)
{
    field_800C11BE = -2;
    func_8006C27C(0xA);
    func_8006CD58();
}
