#include "pad_pif.h"

typedef unsigned long long Ticks;
extern int func_8008F5C0(void *, Ticks, Ticks, Queue *, void *);
extern Ticks func_80098210(Ticks, Ticks);
extern Ticks field_800A8FC0;
extern Ticks func_8008EDC0(void);
extern int pad_initialized;
extern Queue field_802E83C0;
extern void *field_802C0FFC;
extern void si_init_access_queue(void);

int pad_probe_once(Queue *queue, PadByte *present, PadQuery *ports)
{
    Ticks timer[4];
    Queue delay;
    void *message;
    Ticks now;
    register Ticks remaining __asm__("$2");
    Ticks *base;
    register Ticks repeat __asm__("$8");
    int result;

    if (pad_initialized)
        return 0;
    pad_initialized = 1;
    now = func_8008EDC0();
    if (now < func_80098210(field_800A8FC0, 2)) {
        message_queue_init(&delay, &message, 1);
        /* Preserve the one-shot timer arguments in call order. The
         * identity barriers keep the zero interval in t0:t1, form the
         * timer address and subtract in v0:v1 before the o32 copy. */
        remaining = func_80098210(field_800A8FC0, 2);
        repeat = 0;
        __asm__("" : "=r"(repeat) : "0"(repeat));
        base = timer;
        __asm__("" : "=r"(base) : "0"(base));
        remaining -= now;
        __asm__("" : : "r"(remaining));
        func_8008F5C0(base, remaining, repeat, &delay, &message);
        osRecvMesg(&delay, &message, 1);
    }

    pad_channel_count = 4;
    pad_pack_status(0);
    si_begin_transfer(1, &pad_pif);
    osRecvMesg(queue, &message, 1);
    result = si_begin_transfer(0, &pad_pif);
    osRecvMesg(queue, &message, 1);
    pad_unpack_status(present, ports);
    pad_command = 0;
    si_init_access_queue();
    message_queue_init(&field_802E83C0, &field_802C0FFC, 1);
    return result;
}
