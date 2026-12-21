#include "draw_brightness.h"
#include "actors.h"
void draw_set_brightness(short v)
{
    int i;
    for (i = 0; i < BRIGHTNESS_COUNT; i++) field_800C1F80[i] = v;
}
