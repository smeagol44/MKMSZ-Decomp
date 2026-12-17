#include "actors.h"

typedef struct {
    byte *pixels;
    short width, height;
    short x, y;
} FrameView;

void func_8003196C(FrameView *f, u16 render)
{
    switch ((render & 0x30) >> 4) {
    case 0:
        g_current_controller->args[4] = f->x << 16;
        g_current_controller->args[5] = f->y << 16;
        break;
    case 1:
        g_current_controller->args[4] = (f->width - f->x - 1) << 16;
        g_current_controller->args[5] = f->y << 16;
        break;
    case 2:
        g_current_controller->args[4] = f->x << 16;
        g_current_controller->args[5] = (f->height - f->y - 1) << 16;
        break;
    case 3:
        g_current_controller->args[4] = (f->width - f->x - 1) << 16;
        g_current_controller->args[5] = (f->height - f->y - 1) << 16;
        break;
    }
}
