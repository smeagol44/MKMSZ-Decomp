/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern short field_800C255A;
extern short field_802ECE18;
extern void func_80016080(void);
extern int stage_id;
extern void func_80016300();
extern int field_8009A91C;
extern int field_800C11E0;
extern void wess_queue_global_resume(int);
extern short field_800C11AA;
extern short scheduler_mode;

void func_80015088(void)
{
    int var_a0;
    void (*var_a1)();

    if (field_800C255A != 0)
{
        controller_exit_current();
    }
    if ((u16) field_802ECE18 == 2) {
        var_a1 = func_80016300;
        var_a0 = 0x400;
        goto block_6;
    }
    var_a0 = 0x15;
    if ((u16) field_802ECE18 == 0x18) {
        var_a1 = func_80016080;
        field_8009A91C = 1;
        stage_id = field_800C11E0;
block_6:
        controller_clone_alloc(var_a0, var_a1);
    }
    controller_exit_current();
}

void func_80015428(void)
{
    if (scheduler_mode == 1)
{
        field_802ECE18 = 2;
        wess_queue_global_resume(1);
        scheduler_mode = 0;
        field_800C11AA = 0;
    }
    controller_exit_current();
}

void func_8001547C(void)
{
    if (scheduler_mode == 2)
{
        scheduler_mode = 0;
    }
    controller_exit_current();
}

void func_80017F68(byte *arg0)
{

}
