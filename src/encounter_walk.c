#include "action_calls.h"
#include "restart.h"

extern int field_800BF358;
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern int field_802C1928;
extern byte *field_802C1AB8;
extern struct { byte pad0[0x44]; int frame; } *field_802ECD70;
extern int func_800343E8(void);
extern void func_80064C18(int slot, int arg, int value);
extern signed char func_80065200(int x);
extern int func_800672B0(void);
extern void func_80067CD0(byte *base, int index);
/* At 8006E060 there is no argument setup. 8006E15C replaces a0 at
 * 8006E160 without reading it. */
extern void call_8006E15C_no_args(void);
extern void func_8006F588(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define DISTANCE() ABS(player_actor->x - field_802C1900->x)
#define CAN_RESTART() (ABS(distance) < 0x168F8 && g_player_controller->field6B2 && \
    (((int)player_actor->field14 > 0 && (field_802C1900->render & 0x10)) || \
     ((int)player_actor->field14 < 0 && !(field_802C1900->render & 0x10))) && \
    func_80016008((1000 - (short)field_800C11DC->field654 * 10) >> 1) == 0x8000)

void func_8006DCD4(void)
{
    byte unused[0x10]; /* Reserved between argument area and saved registers. */
    int distance, step;
    register int previous __asm__("$17");
    int frame;
    /* 8006DE5C and 8006DE78 can test s1 before the first frame step. */
    __asm__("" : "=r"(previous));
    frame = previous;

    step = field_800C11DC->arg0;
    distance = DISTANCE();
    if (CAN_RESTART())
        goto restart;
    if (distance > 0xF0A5) {
        g_current_controller->action = 0x305;
        field_802ECD70->frame = 0;
        func_80067CD0(field_802C1AB8, 2);
        while ((distance > 0x7DE4 ||
                ((g_player_controller->action != 0x210) & (g_player_controller->action != 0x215))) &&
               (DISTANCE() > 0xF0A5 || frame != 37) &&
               (func_800343E8() & 0xFFFF) == 0x8000) {
            if ((frame == 17) | (frame == 33)) {
                func_80064C18(0x208, 0, func_80065200(field_802C1900->x));
                func_80064C18(0x22D, 0, func_80065200(field_802C1900->x));
            }
            frame = func_800672B0();
            if (frame == 37)
                field_802ECD70->frame = 5;
            if ((u32)(frame - 6) < 11 || (u32)(frame - 22) < 11) {
                if (step < 0 && field_802C1900->x + step < field_800BF358) {
                    field_802C1900->x = field_800BF358;
                    return;
                }
                if (step > 0 && field_802C1900->x + step > field_802C1928) {
                    field_802C1900->x = field_802C1928;
                    return;
                }
                field_802C1900->x += step;
            }
            if (CAN_RESTART()) {
restart:
                call_8006E15C_no_args();
                RESUME_WITH_TARGET(func_8006F588);
                return;
            }
            controller_wait(2);
            distance = DISTANCE();
        }
    }
}
