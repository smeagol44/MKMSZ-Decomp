#include "actors.h"
extern byte *animation_select_stream(u16 bank, short index);
extern void animation_rate_init(u16 period);
extern byte field_8009F84C[];
#define SAVED(c) (*(byte **)&(c)->args[3])
#define SCAN(c) (*(u32 **)&(c)->args[5])
void fighter_loop_primary_13(void)
{
    Controller *c;
    u32 *p;
    g_current_controller->action = 0x303;
    SAVED(g_current_controller) = g_current_controller->stream;
    animation_select_stream(0, 13);
    SCAN(g_current_controller) = (u32 *)g_current_controller->stream;
    animation_rate_init(field_8009F84C[g_current_controller->actor->kind] >> 1);
    c = g_current_controller;
    while (*SCAN(c) == 8) {
        p = *(u32 * volatile *)&c->args[5];
        SCAN(c) = p + 2;
        SCAN(c) = (u32 *)p[2];
    }
    c = g_current_controller;
    SCAN(c) += 6;
    while (*SCAN(c) != 1)
        SCAN(c)++;
    {
        Controller *k = g_current_controller;
        byte *saved = SAVED(k);
        if ((byte *)SCAN(k) >= saved && saved >= k->stream)
            k->stream = saved;
    }
}
