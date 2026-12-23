#include "display_task.h"
#include "draw_queue.h"
#include "thread_setup.h"
#include "message_queue.h"

typedef unsigned long long Ticks;
extern int D_80000300;
extern volatile int D_800EEC24, D_8010BD0C, display_list_index, D_802E7298, pending_framebuffer, D_802ECCC0;
extern byte *decode_buffer;
extern byte field_801AE420[], field_802C1970[], controller_pak[];
extern void display_event_thread(void *), display_timer_thread(void *), audio_start_driver(void), pad_initialize_input(void *);
extern void osViSetEvent(Queue *, void *, u32);
extern void osSetEventMesg(int, Queue *, void *);
extern int osSetTimer(void *, Ticks, Ticks, Queue *, void *);
extern Ticks func_80098210(Ticks, Ticks);
extern Ticks osClockRate;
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
        display_lists[i].dl = (Gfx *)(field_80291C20 + i * DISPLAY_LIST_STRIDE);
        display_lists[i].f4 = (int)decode_buffer;
        display_lists[i].available = 1;
    }
    for (i = 0; i < FRAMEBUFFER_SLOTS; i++) {
        field_80111FE0[i].address = (u32)(field_80300000 + i * FRAMEBUFFER_STRIDE);
        field_80111FE0[i].available = 1;
    }

    display_list_index = -1;
    D_8010BD0C = -1;
    D_800EEC24 = -1;
    pending_framebuffer = -1;
    field_80111DC4 = -1;
    D_802E7298 = -1;
    D_802ECCC0 = -1;

    pad_initialize_input(controller_pak);
    osCreateMesgQueue((Queue *)field_802C1970, field_801AE4C8, 32);
    osSetEventMesg(DISPLAY_EVENT_PRE_NMI, (Queue *)field_802C1970, (void *)DISPLAY_MSG_PRE_NMI);
    osSetEventMesg(DISPLAY_EVENT_SP, (Queue *)field_802C1970, (void *)DISPLAY_MSG_SP_DONE);
    osSetEventMesg(DISPLAY_EVENT_DP, (Queue *)field_802C1970, (void *)DISPLAY_MSG_DP_SYNC);
    osViSetEvent((Queue *)field_802C1970, (void *)DISPLAY_MSG_FRAME, 1);

    osCreateThread(&field_800B6048, 4, display_event_thread, 0, initial_frame_4 + sizeof(initial_frame_4), 90);
    osStartThread(&field_800B6048);
    if (D_80000300 == 0) {
        osCreateThread(&field_800B7200, 8, display_timer_thread, 0, initial_frame_8 + sizeof(initial_frame_8), 85);
        osStartThread(&field_800B7200);
        osCreateMesgQueue((Queue *)field_801AE420, field_80112018, 2);
        osSetTimer(field_802C19A0, 0, func_80098210(osClockRate * 16666, 1000000),
                      (Queue *)field_801AE420, 0);
    }
    audio_start_driver();
}
