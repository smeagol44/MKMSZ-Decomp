/* Delta X: a deterministic host compatibility layer for the platform routines that
 * recovered N64 code calls. Synthetic and isolated: nothing in src/, byward/ or
 * any N64 build includes it, and it is not a scheduler.
 *
 * Every routine keeps its libultra name and argument list, and services.tsv binds
 * the linker labels that recovered C uses (func_8008F1A0 for osRecvMesg, for
 * example) to these names. Records that cross the boundary keep the target
 * layout on 32-bit host ABIs (tools/host_abi.py); compat_check_layout() states
 * the sizes. The model is single-threaded and deterministic:
 *
 *   time         a virtual Count register at 46,875,000 Hz, advanced only by
 *                compat_advance(); timers and the VI retrace fire from it, every
 *                event due at one count at that instant (timers in the order
 *                they were set, then the field), the endpoint included, so a
 *                split advance delivers what one combined advance does
 *   interrupts   an enable flag and a mask, saved and restored as libultra does
 *   messages     libultra queue semantics; a blocking receive on an empty queue
 *                calls compat_block_hook (the host's scheduler) and, if the queue
 *                is still empty, returns -1 and counts a would-block event
 *   devices      VI, AI, SP, PI and controllers record their requests for the
 *                host; PI DMA copies from a cartridge image the host registers
 *   formatting   sprintf with libultra's integer, character and string
 *                conversions; any other conversion fails closed
 *
 * Threads, the context switch and Controller Pak storage are not in this layer.
 */
#ifndef DELTA10_COMPAT_H
#define DELTA10_COMPAT_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

typedef void *OSMesg;
typedef uint32_t OSIntMask;
typedef uint64_t OSTime;
typedef uint32_t OSEvent;

typedef struct OSMesgQueue {
    void *mtqueue;              /* waiting receivers; unused by a single-threaded host */
    void *fullqueue;            /* waiting senders */
    int32_t validCount;
    int32_t first;
    int32_t msgCount;
    OSMesg *msg;
} OSMesgQueue;

typedef struct OSTimer {
    struct OSTimer *next, *prev;
    OSTime interval;
    OSTime value;
    OSMesgQueue *mq;
    OSMesg msg;
} OSTimer;

typedef struct { uint16_t type; uint8_t status; uint8_t errnum; } OSContStatus;
typedef struct { uint16_t button; int8_t stick_x; int8_t stick_y; uint8_t errnum; } OSContPad;
typedef struct { uint16_t type; uint8_t pri; uint8_t status; OSMesgQueue *retQueue; } OSIoMesgHdr;
typedef struct { OSIoMesgHdr hdr; void *dramAddr; uint32_t devAddr; uint32_t size; void *piHandle; } OSIoMesg;

#define OS_MESG_NOBLOCK 0
#define OS_MESG_BLOCK 1
#define OS_EVENT_SI 5
#define OS_EVENT_SP 4
#define OS_EVENT_DP 9
#define OS_EVENT_PI 8
#define OS_NUM_EVENTS 15
#define COMPAT_COUNT_HZ 46875000u
#define COMPAT_MAXCONTROLLERS 4

/* Platform routines, by libultra name. */
void osInvalDCache(void *vaddr, int32_t nbytes);
void osInvalICache(void *vaddr, int32_t nbytes);
void osWritebackDCache(void *vaddr, int32_t nbytes);
void osWritebackDCacheAll(void);
uint32_t __osDisableInt(void);
void __osRestoreInt(uint32_t enabled);
OSIntMask osGetIntMask(void);
OSIntMask osSetIntMask(OSIntMask mask);
uint32_t osGetCount(void);
OSTime osGetTime(void);
int compat_sprintf(char *out, const char *fmt, ...);   /* sprintf at 8008E880; not named sprintf, so a hosted build cannot bind the C library's */
void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, int32_t count);
int32_t osSendMesg(OSMesgQueue *mq, OSMesg msg, int32_t flag);
int32_t osJamMesg(OSMesgQueue *mq, OSMesg msg, int32_t flag);
int32_t osRecvMesg(OSMesgQueue *mq, OSMesg *msg, int32_t flag);
void osSetEventMesg(OSEvent e, OSMesgQueue *mq, OSMesg msg);
void osViSetEvent(OSMesgQueue *mq, OSMesg msg, uint32_t retrace_count);
int osSetTimer(OSTimer *t, OSTime countdown, OSTime interval, OSMesgQueue *mq, OSMesg msg);
void osViSetMode(void *mode);
void osViBlack(uint8_t active);
void osViSwapBuffer(void *frame);
void osViSetSpecialFeatures(uint32_t features);
int32_t osAiSetFrequency(uint32_t frequency);
uint32_t osAiGetLength(void);
int32_t __osAiDeviceBusy(void);
int32_t __osSiDeviceBusy(void);
int32_t __osSpDeviceBusy(void);
void osSpTaskLoad(void *task);
void osSpTaskStartGo(void *task);
void osSpTaskYield(void);
uint32_t osSpTaskYielded(void *task);
int32_t osContStartQuery(OSMesgQueue *mq);
void osContGetQuery(OSContStatus *status);
void osContGetReadData(OSContPad *pad);
int32_t osContSetCh(uint8_t channels);
int32_t osPiStartDma(OSIoMesg *mb, int32_t priority, int32_t direction, uint32_t dev_addr, void *vaddr,
                     uint32_t nbytes, OSMesgQueue *mq);
uint32_t osVirtualToPhysical(void *vaddr);

/* Runtime helpers of the target build (runtime64.c). */
int64_t func_800980A0(int64_t n, int64_t d);
uint64_t func_80098210(uint64_t n, uint64_t d);
extern void (*compat_trap_handler)(int code);

/* The host side of the layer. */
typedef struct {
    uint64_t count;                     /* virtual Count, 46,875,000 Hz */
    uint64_t last_field;                /* count of the last VI field delivered */
    uint32_t int_enabled, int_mask;
    uint32_t would_block, format_errors, unmapped;
    uint32_t vi_frames, vi_black, vi_features, vi_mode_sets, vi_swaps;
    void *vi_mode, *vi_frame;
    uint32_t ai_frequency, ai_length;
    uint32_t sp_tasks, sp_yields;
    uint32_t pi_dmas, pi_bytes;
    uint32_t cont_channels, cont_queries;
} CompatState;
extern CompatState compat;

void compat_reset(void);
void compat_advance(uint64_t counts);                       /* fires timers and VI retraces due in (count, count + counts] */
void compat_raise(OSEvent e);                               /* delivers a registered event message */
void compat_set_pad(int channel, uint16_t buttons, int8_t x, int8_t y);
void compat_set_cart(const uint8_t *image, uint32_t size);  /* PI DMA source, read-only */
int compat_map(void *host, uint32_t target_vaddr, uint32_t size);  /* osVirtualToPhysical */
extern void (*compat_block_hook)(OSMesgQueue *mq);
int compat_vformat(char *out, size_t cap, const char *fmt, va_list ap);
int compat_check_layout(void);  /* 0 when the boundary records have their o32 sizes */

#endif
