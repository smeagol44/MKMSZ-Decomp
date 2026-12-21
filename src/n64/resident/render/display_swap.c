#include "display_task.h"

extern FramebufferSlot field_80111FE0[];
extern int D_80000300;
extern int D_800A826C;
extern int D_800A8270;
extern int D_800A86CC;
extern int D_800A86D0;
extern int D_800A86DC;
extern int D_800A86E0;
extern int D_800A8B2C;
extern int D_800A8B30;
extern int D_8010BD08;
extern int D_80111F00;
extern int D_80111FC4;
extern volatile int D_802E7298;
extern volatile int D_802E7DAC;
extern int field_8009A9D0;
extern int field_800C1140;
extern void display_request_schedule(void);
extern void func_8008B120(int);
extern void func_8008AC70(u32);
extern void func_8008ADE0(void *);
extern int field_8009A540;
extern int field_8009F6F0;
extern int field_802909CC;

void display_swap_framebuffer(void)
{
    int saved_ntsc, saved_mpal;
    int h_start, changed;
    /* Allocation only. The X scale is loaded here, never inherited in a1. */
    register int saved_pal __asm__("$5");
    int saved_y_scale;
    int saved_v_start;
    int slot;
    FramebufferSlot *buffer;

    slot = D_802E7DAC;
    D_802E7DAC = -1;
    D_802E7298 = slot;
    if (field_8009A540 != 0) {
        field_802909CC = 1;
        func_8008AC70(field_8009F6F0);
        field_8009A540 = 0;
        if (D_80000300 == 1) {
            int *x_scale = &D_800A8270;
            saved_ntsc = *x_scale;
            *x_scale = 0x21A;
            D_8010BD08 = D_800A826C;
            D_80111FC4 = saved_ntsc;
            D_800A826C = (u32)D_800A826C + 0xFFFF0;
        } else if (D_80000300 == 2) {
            int *x_scale = &D_800A8B30;
            saved_mpal = *x_scale;
            *x_scale = 0x21A;
            D_8010BD08 = D_800A8B2C;
            D_80111FC4 = saved_mpal;
            D_800A8B2C = (u32)D_800A8B2C + 0xFFFF0;
        } else {
            int *x_scale = &D_800A86D0;
            saved_pal = *x_scale;
            h_start = D_800A86CC;
            saved_y_scale = D_800A86DC;
            saved_v_start = D_800A86E0;
            *x_scale = 0x21A;
            changed = (u32)h_start + 0xFFFF0;
            D_800A86DC = 0x358;
            D_800A86E0 = 0x320258;
            D_8010BD08 = h_start;
            D_80111FC4 = saved_pal;
            D_80111F00 = saved_y_scale;
            field_800C1140 = saved_v_start;
            D_800A86CC = changed;
        }
        field_8009A9D0 = 1;
        func_8008B120(0);
    }
    /* Preserve the unchecked O32 slot arithmetic on the incoming index. */
    buffer = (FramebufferSlot *)((u32)field_80111FE0 + (u32)slot * sizeof(FramebufferSlot));
    func_8008ADE0((void *)buffer->address);
    display_request_schedule();
}
