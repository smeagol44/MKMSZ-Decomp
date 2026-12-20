#include "actors.h"
typedef struct { byte pad[0x2C]; int x, y; byte pad2[0x14]; } Region;
extern Region *D_8011152C;
extern Actor *field_802C1900;
extern int func_80066F94(int *p, int x, int y);

int fortress_test_boss_hit(int *p)
{
    int x, dx, fx;
    dx = (D_8011152C[*p].x * *(short *)&field_802C1900->scale) >> 8 << 8;
    fx = field_802C1900->x;
    if (!(field_802C1900->render & 0x10))
        x = (fx - dx) >> 8;
    else
        x = (dx + fx) >> 8;
    return func_80066F94(p, x,
        (((D_8011152C[*p].y * *(short *)&field_802C1900->scale) >> 8 << 8) + field_802C1900->y) >> 8);
}
