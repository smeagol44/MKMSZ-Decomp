#include "actors.h"

typedef struct {
    byte pad0[0x1420];
    int x, y, z;
    byte pad142C[4];
    short left;
    byte pad1432[6];
    short right;
} Floor;

typedef struct {
    byte pad0[0xC];
    int base;
    byte pad10[0x1C];
    int x;
    byte pad30[0x18];
} Region;

extern void controller_wait(int ticks);
extern int point_outside_view(int x, int y, int z);
extern void sfx_play_panned(int slot, int arg, int value);
extern Floor *D_800C2568;
extern Region *scene_objects;
extern byte *D_802E729C;
extern short D_802F2948[];

#define CI(o) (*(int *)((byte *)c + (o)))

void water_run_floating_platform(void) {
    int unused[10];
    Floor *f;
    Region *regions;
    byte *stage;
    int d, d2;
    Floor *f2;
    int i0, i1;
    u32 offset;
    int step;
    int dy;
    int frame;
    int px;
    int v;
    Controller *c;

    offset = 0;
    step = 4;
    sfx_play_panned(0xE4, 0, 0);
    unused[0] = -0x90;
    for (;;) {
        dy = 0x28;
        frame++;
        if ((player_actor->y >> 8) == D_800C2568->y) {
            px = player_actor->x >> 8;
            if (!(px < D_800C2568->x + D_800C2568->left) && !(D_800C2568->x + D_800C2568->right < px)) {
                player_actor->x += step << 8;
                dy = 0x40;
            }
        }
        if (point_outside_view(D_800C2568->x, D_800C2568->y, D_800C2568->z) == 0 && (frame & 0xF) == 0) {
            c = g_current_controller;
            f = D_800C2568;
            CI(0x704) = 0x20;
            CI(0x6F4) = (step + f->x) << 8;
            CI(0x6F8) = (f->y + dy) << 8;
            CI(0x6FC) = 0;
            CI(0x700) = 9;
            CI(0x70C) = 0x14;
            d = step + 0x6C;
            CI(0x6F4) = (f->x + d) << 8;
            CI(0x6F8) -= 0x1000;
            CI(0x700) = 9;
            CI(0x70C) = 0x14;
            d2 = step - 0x6C;
            CI(0x6F4) = (f->x + d2) << 8;
            CI(0x700) = 9;
            CI(0x70C) = 0x14;
        }
        regions = scene_objects;
        stage = D_802E729C;
        f2 = D_800C2568;
        i0 = D_802F2948[0];
        i1 = D_802F2948[1];
        v = regions[i0].base + offset;
        offset += step;
        regions[i1].x = v;
        regions[i0].x = v;
        f2->x = v;
        *(int *)(stage + 0x99C) = v;
        if (offset > 0x888) {
            step = -step;
            offset += step;
        }
        controller_wait(2);
    }
}
