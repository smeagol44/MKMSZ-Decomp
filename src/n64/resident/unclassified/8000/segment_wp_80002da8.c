#include "actors.h"
extern int *stage_texture_group;
extern int *stage_texture_package;
void stage_set_texture_package(int *p)
{
    int *old = p;
    p++;
    stage_texture_group = p;
    stage_texture_package = old;
}
