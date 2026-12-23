#include "display_task.h"
#include "draw_queue.h"
#include "thread_setup.h"
#include "message_queue.h"

typedef unsigned long long Ticks;
extern int D_80000300;
extern volatile int D_800EEC24, D_8010BD0C, D_80291C00, D_802E7298, D_802E7DAC, D_802ECCC0;
extern byte *field_80112014;
extern byte field_801AE420[], field_802C1970[], field_801AE688[];
extern void display_event_thread(void *), display_timer_thread(void *), audio_start_driver(void), pad_initialize_input(void *);
extern void func_8008ABC0(Queue *, void *, u32);
extern void func_8008F450(int, Queue *, void *);
extern int func_8008F5C0(void *, Ticks, Ticks, Queue *, void *);
extern Ticks func_80098210(Ticks, Ticks);
extern Ticks field_800A8FC0;
extern Thread field_800B6048, field_800B7200;
extern int field_80111DC4;
/* 8008ECD0 sets the saved sp to stack_top - 16. Only these initial
 * windows are described, without assuming the full stack sizes. */
extern byte initial_frame_4[16], initial_frame_8[16];
extern void *field_80112018[], *field_801AE4C8[];
extern byte field_80291C20[], field_802C19A0[], field_80300000[];
extern FramebufferSlot field_80111FE0[];

void display_setup_tasks(void)
{
    int i;
    for (i = 0; i < DISPLAY_LIST_SLOTS; i++) {
        field_802C1B38[i].dl = (Gfx *)(field_80291C20 + i * DISPLAY_LIST_STRIDE);
        field_802C1B38[i].f4 = (int)field_80112014;
        field_802C1B38[i].available = 1;
    }
    for (i = 0; i < FRAMEBUFFER_SLOTS; i++) {
        field_80111FE0[i].address = (u32)(field_80300000 + i * FRAMEBUFFER_STRIDE);
        field_80111FE0[i].available = 1;
    }

    D_80291C00 = -1;
    D_8010BD0C = -1;
    D_800EEC24 = -1;
    D_802E7DAC = -1;
    field_80111DC4 = -1;
    D_802E7298 = -1;
    D_802ECCC0 = -1;

    pad_initialize_input(field_801AE688);
    message_queue_init((Queue *)field_802C1970, field_801AE4C8, 32);
    func_8008F450(DISPLAY_EVENT_PRE_NMI, (Queue *)field_802C1970, (void *)DISPLAY_MSG_PRE_NMI);
    func_8008F450(DISPLAY_EVENT_SP, (Queue *)field_802C1970, (void *)DISPLAY_MSG_SP_DONE);
    func_8008F450(DISPLAY_EVENT_DP, (Queue *)field_802C1970, (void *)DISPLAY_MSG_DP_SYNC);
    func_8008ABC0((Queue *)field_802C1970, (void *)DISPLAY_MSG_FRAME, 1);

    func_8008ECD0(&field_800B6048, 4, display_event_thread, 0, initial_frame_4 + sizeof(initial_frame_4), 90);
    func_8008F660(&field_800B6048);
    if (D_80000300 == 0) {
        func_8008ECD0(&field_800B7200, 8, display_timer_thread, 0, initial_frame_8 + sizeof(initial_frame_8), 85);
        func_8008F660(&field_800B7200);
        message_queue_init((Queue *)field_801AE420, field_80112018, 2);
        func_8008F5C0(field_802C19A0, 0, func_80098210(field_800A8FC0 * 16666, 1000000),
                      (Queue *)field_801AE420, 0);
    }
    audio_start_driver();
}
