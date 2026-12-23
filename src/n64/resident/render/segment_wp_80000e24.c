#include "display_task.h"
extern void display_schedule_sp_tasks(void);
extern void display_request_schedule(void);
extern int audio_next_task(void);
extern unsigned osViGetCurrentFramebuffer(void);
extern int D_80000300;
extern int field_8009A530;
extern int D_8009A534;
extern void *D_8009A538;
extern void (*field_800B43C0)(void);
extern FramebufferSlot field_80111FE0[];
extern int D_802E7298;
extern volatile int D_802ECCC0;

void display_handle_frame_tick(void)
{
    u32 address;
    int slot;

    if (D_8009A534 != 0) {
        D_8009A538 = (void *)(u32)D_8009A534;
        D_8009A534 = 0;
        display_schedule_sp_tasks();
    }
    /* An unknown framebuffer maps to -1. Release only on a change. */
    address = osViGetCurrentFramebuffer();
    if (address == field_80111FE0[0].address)
        slot = 0;
    else
        slot = (address != field_80111FE0[1].address) ? -1 : 1;
    if (slot != D_802ECCC0) {
        if (D_802ECCC0 >= 0)
            field_80111FE0[D_802ECCC0].available = 1;
        D_802ECCC0 = slot;
        D_802E7298 = -1;
        display_request_schedule();
    }
    if (field_8009A530 != 0)
        D_8009A534 = audio_next_task();
    if (D_80000300 != 0 && field_800B43C0 != 0)
        field_800B43C0();
}
