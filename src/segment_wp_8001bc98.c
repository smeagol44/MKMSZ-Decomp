#include "actors.h"
typedef struct { short storage, busy; } TextureSlot;
typedef struct {
    short flags, field2, width, height, draw_w, draw_h;
    TextureSlot slot;
} Texture;
extern Texture textures[];
extern void func_8001D6EC(int, byte *, int, int, int);
extern void controller_wait(int);
void func_8001BC98(void)
{
    int delay = g_current_controller->arg0;
    byte *data, *next;
    int i;
    int width;
    short slot;
    int size;
    for (;;) {
        data = (byte *)g_current_controller->args[6];
        for (i = 0; i < *(int *)&g_current_controller->actor; i++) {
            width = *(short *)(data + 4);
            next = data + 12;
            if (*(int *)data) width >>= 1;
            slot = *(short *)(data + 8);
            func_8001D6EC(1, next, slot, textures[slot].draw_w, textures[slot].draw_h);
            size = width * *(short *)(data + 6);
            next += (size >> 1) * 2;
            if (size & 3) next += 2;
            controller_wait((u16)delay);
            data = next;
        }
    }
}
