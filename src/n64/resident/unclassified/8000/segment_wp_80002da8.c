#include "actors.h"
extern int *D_802C0F90;
extern int *D_802C1790;
void stage_set_texture_package(int *p)
{
    int *old = p;
    p++;
    D_802C0F90 = p;
    D_802C1790 = old;
}
