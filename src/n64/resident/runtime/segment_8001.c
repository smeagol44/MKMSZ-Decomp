/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern short field_800C255A;
extern short field_802ECE18;
extern void dispatch_stage_loader(void);
extern int stage_id;
extern void pause_menu_process(void);
extern int field_8009A91C;
extern int field_800C11E0;
extern void wess_queue_global_resume(int);
extern short field_800C11AA;
extern short scheduler_mode;

void pause_stage_event_dispatch(void)
{
    int type;
    Process entry;

    if (field_800C255A != 0) {
        controller_exit_current();
    }
    if ((u16) field_802ECE18 == 2) {
        entry = pause_menu_process;
        type = 0x400;
        goto launch;
    }
    type = 0x15;
    if ((u16) field_802ECE18 == 0x18) {
        entry = dispatch_stage_loader;
        field_8009A91C = 1;
        stage_id = field_800C11E0;
launch:
        controller_clone_alloc(type, entry);
    }
    controller_exit_current();
}

/* A delayed release checks only scheduler mode. Even an intervening
 * inventory isolation cannot protect its input mode from this write. */
void pause_start_release(void)
{
    if (scheduler_mode == 1) {
        field_802ECE18 = 2;
        wess_queue_global_resume(1);
        scheduler_mode = 0;
        field_800C11AA = 0;
    }
    controller_exit_current();
}

void input_second_release_start(void)
{
    if (scheduler_mode == 2) {
        scheduler_mode = 0;
    }
    controller_exit_current();
}

void debug_discard_text(byte *arg0)
{

}
