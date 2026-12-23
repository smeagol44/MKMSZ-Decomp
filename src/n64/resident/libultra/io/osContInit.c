#include "pad_pif.h"

typedef unsigned long long Ticks;
extern int osSetTimer(void *, Ticks, Ticks, Queue *, void *);
extern Ticks func_80098210(Ticks, Ticks);
extern Ticks osClockRate;
extern Ticks osGetTime(void);
extern int pad_initialized;
extern Queue __osEepromTimerQ;
extern void *__osEepromTimerMsg;
extern void __osSiCreateAccessQueue(void);

int osContInit(Queue *queue, PadByte *present, PadQuery *ports)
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
    now = osGetTime();
    if (now < func_80098210(osClockRate, 2)) {
        osCreateMesgQueue(&delay, &message, 1);
        /* Preserve the one-shot timer arguments in call order. The
         * identity barriers keep the zero interval in t0:t1, form the
         * timer address and subtract in v0:v1 before the o32 copy. */
        remaining = func_80098210(osClockRate, 2);
        repeat = 0;
        __asm__("" : "=r"(repeat) : "0"(repeat));
        base = timer;
        __asm__("" : "=r"(base) : "0"(base));
        remaining -= now;
        __asm__("" : : "r"(remaining));
        osSetTimer(base, remaining, repeat, &delay, &message);
        osRecvMesg(&delay, &message, 1);
    }

    __osMaxControllers = 4;
    __osPackRequestData(0);
    __osSiRawStartDma(1, &__osContPifRam);
    osRecvMesg(queue, &message, 1);
    result = __osSiRawStartDma(0, &__osContPifRam);
    osRecvMesg(queue, &message, 1);
    __osContGetInitData(present, ports);
    __osContLastCmd = 0;
    __osSiCreateAccessQueue();
    osCreateMesgQueue(&__osEepromTimerQ, &__osEepromTimerMsg, 1);
    return result;
}
