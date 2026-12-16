#include "actors.h"
typedef struct Img {
    int packed;
    short w;
    short h;
    int pad8;
    short data[1];
} Img;
extern Controller *g_current_controller;
void func_80038048(Img **out) {
    int unused;
    Img *p;
    int i;
    p = (Img *)g_current_controller->args[6];
    *out = p;
    for (i = 0; i < (int)g_current_controller->actor - 1; i++) {
        int n = p->w;
        short *d = p->data;
        int size;
        if (p->packed) n = p->w >> 1;
        size = n * p->h;
        d += size >> 1;
        if (size & 3) d++;
        p = (Img *)d;
        out[1] = p;
        out++;
    }
}
