#include "display_task.h"

extern void display_start_sp_task(void *task);
extern void display_patch_graphics_task(int index);
extern void osSpTaskYield(void);
extern void *D_8009A53C;
extern void *D_8009A538;
extern short D_800BF35E;
extern volatile unsigned short D_800C11E8;
extern volatile int D_800EEC24;
extern volatile int D_8010BD0C;
extern volatile int pending_framebuffer;
extern volatile FramebufferSlot field_80111FE0[];
extern int D_80000300;
extern int D_80111FC4;
extern int D_8010BD08;
extern int D_80111F00;
extern int field_800C1140;
extern int D_800A8270;
extern int D_800A826C;
extern int D_800A8B30;
extern int D_800A8B2C;
extern int D_800A86D0;
extern int D_800A86CC;
extern int D_800A86DC;
extern int D_800A86E0;
extern int frame_loop_enabled;
extern int field_800A0318;
extern int pi_transfers_blocked;
extern short scheduler_mode;
extern void osViBlack(int);
extern void wess_stop_all(void);
extern void pad_cancel_pulses(void);

void display_schedule_sp_tasks(void)
{
    void *audio_task;
    int i;

    /* A pending audio task can preempt graphics. The SP completion
     * handler tests whether the graphics task actually yielded. */
    if (D_8009A53C != 0)
        return;
    audio_task = D_8009A538;
    if (audio_task != 0) {
        D_8009A53C = audio_task;
        D_8009A538 = 0;
        if (D_800EEC24 >= 0) {
            D_800C11E8 = 1;
            D_800BF35E = 0;
            osSpTaskYield();
        } else {
            D_800BF35E = 1;
            display_start_sp_task(audio_task);
        }
        return;
    }
    /* Resume a yielded task before assigning another framebuffer. */
    if (D_800C11E8 != 0) {
        D_800C11E8 = 0;
        display_start_sp_task(&D_8009A548);
        return;
    }
    if (pending_framebuffer < 0 && D_800EEC24 < 0 && D_8010BD0C >= 0) {
        for (i = 0; i < FRAMEBUFFER_SLOTS; i++) {
            if (field_80111FE0[i].available != 0) {
                field_80111FE0[i].available = 0;
                D_800EEC24 = D_8010BD0C;
                pending_framebuffer = i;
                D_8010BD0C = -1;
                D_8009A548.flags = 0;
                display_patch_graphics_task(D_800EEC24);
                display_start_sp_task(&D_8009A548);
                return;
            }
        }
    }
}

void display_handle_pre_nmi(void)
{
    if (D_80000300 == 1) {
        D_800A8270 = D_80111FC4;
        D_800A826C = D_8010BD08;
    } else if (D_80000300 == 2) {
        D_800A8B30 = D_80111FC4;
        D_800A8B2C = D_8010BD08;
    } else {
        D_800A86D0 = D_80111FC4;
        D_800A86CC = D_8010BD08;
        D_800A86DC = D_80111F00;
        D_800A86E0 = field_800C1140;
    }
    frame_loop_enabled = 0;
    osViBlack(1);
    scheduler_mode = 3;
    pi_transfers_blocked = 1;
    wess_stop_all();
    pad_cancel_pulses();
    pad_cancel_pulses();
    field_800A0318 = 0;
}
