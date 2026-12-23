#include "display_task.h"
extern int osRecvMesg(void *, void *, int);
extern byte field_802C1970[];
extern void display_handle_sp_completion(void), display_swap_framebuffer(void), display_handle_frame_tick(void);
extern void display_schedule_sp_tasks(void), display_handle_pre_nmi(void);

void display_event_thread(void *unused)
{
    int message;
    for (;;) {
        osRecvMesg(field_802C1970, &message, 1);
        switch (message) {
        case DISPLAY_MSG_SP_DONE: display_handle_sp_completion(); break;
        case DISPLAY_MSG_DP_SYNC: display_swap_framebuffer(); break;
        case DISPLAY_MSG_FRAME: display_handle_frame_tick(); break;
        case DISPLAY_MSG_SCHEDULE: display_schedule_sp_tasks(); break;
        case DISPLAY_MSG_PRE_NMI: display_handle_pre_nmi(); break;
        }
    }
}
