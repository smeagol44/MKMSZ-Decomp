/* Display threads and their events. */
#include "display_task.h"
#include "draw_queue.h"
#include "actors.h"

/* This symbol starts at +0xC of the first DrawBuffer. Keep the
 * volatile release store through that original interior binding. */
typedef struct { int available; int pad[4]; } DrawRelease;
extern void display_request_schedule(void);
extern void display_start_sp_task(void *task);
extern int osSpTaskYielded(void *);
extern void *D_8009A53C;
extern short D_800BF35E;
extern volatile unsigned short D_800C11E8;
extern volatile int D_800EEC24;
extern volatile DrawRelease field_802C1B44[];
extern void display_schedule_sp_tasks(void);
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
extern int pending_framebuffer;
extern char D_80098340[];
extern char D_80098270[];
extern char D_800A7F60[];
extern int osRecvMesg(void *, void *, int);
extern byte field_801AE420[];

void display_timer_thread(void *unused) {
    for (;;) {
        osRecvMesg(field_801AE420, 0, 1);
        if (field_800B43C0) field_800B43C0();
    }
}

void display_handle_sp_completion(void)
{
    if (D_8009A53C != 0) {
        if (D_800BF35E != 0) {
            D_8009A53C = 0;
        } else {
            if (osSpTaskYielded(&D_8009A548) == 0) {
                D_800C11E8 = 0;
                field_802C1B44[D_800EEC24].available = 1;
                D_800EEC24 = -1;
            }
            display_start_sp_task(D_8009A53C);
            D_800BF35E = 1;
            return;
        }
    } else {
        field_802C1B44[D_800EEC24].available = 1;
        D_800EEC24 = -1;
    }
    display_request_schedule();
}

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

void display_patch_graphics_task(int index)
{
    Gfx *g = display_lists[index].dl;
    g->w0 = 0xBC000406;
    g->w1 = field_80111FE0[pending_framebuffer].address - 0x80000000;
    D_8009A548.ucode_boot_size = D_80098340 - D_80098270;
    D_8009A548.data_ptr = (u32 *)display_lists[index].dl;
    D_8009A548.data_size = display_lists[index].command_bytes;
    D_8009A548.output_buff_size = (u32 *)D_800A7F60;
}
