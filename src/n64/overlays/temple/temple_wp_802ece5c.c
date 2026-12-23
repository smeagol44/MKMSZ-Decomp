#include "actors.h"
typedef struct {
    byte pad[0x12C];
    int field12C;
    int field130;
    byte pad134[4];
    int field138;
    int field13C;
    byte pad140[0x3BC];
    int field4FC;
} Stage729C;
extern Stage729C *D_802E729C;
extern byte D_801AE583[];
extern unsigned short g_stage_selector;

void temple_begin_boss_defeat(void)
{
    register Stage729C *s __asm__("$3") = D_802E729C;
    Actor *a;
    int x;
    s->field4FC -= 0x384;
    D_801AE583[0] = 1;
    s->field138 = 0x80;
    s->field13C = 0x40;
    a = g_current_controller->actor;
    x = a->x >> 8;
    if (a->render & 0x10)
        x -= 0x3A;
    else
        x += 0x3A;
    s->field12C = x;
    g_stage_selector = 4;
    D_802E729C->field130 = g_current_controller->actor->y >> 8;
}
