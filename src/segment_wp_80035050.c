#include "actors.h"
typedef struct { byte pad0[0x14]; int field14; byte pad18[0x40]; int field58; } Mover;
void func_80035050(Mover *m, int d)
{
    if (m->field58 > 0) {
        m->field58 -= d;
        if (m->field58 < 0) m->field58 = 0;
    } else {
        m->field58 += d;
        if (m->field58 > 0) m->field58 = 0;
    }
    m->field14 = m->field58;
}
