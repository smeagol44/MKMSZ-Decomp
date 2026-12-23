#include "display_task.h"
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
