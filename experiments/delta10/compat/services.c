/* Delta X: the deterministic platform services of compat.h. See compat.h for the model. */
#include "compat.h"

CompatState compat;
void (*compat_block_hook)(OSMesgQueue *mq);

static struct { OSMesgQueue *mq; OSMesg msg; } events[OS_NUM_EVENTS];
static struct { OSMesgQueue *mq; OSMesg msg; uint32_t every, left; } retrace;
static OSTimer *timers;
static OSContPad pads[COMPAT_MAXCONTROLLERS];
static const uint8_t *cart;
static uint32_t cart_size;
#define MAPS 8
static struct { uintptr_t host; uint32_t vaddr, size; } maps[MAPS];

void compat_reset(void)
{
    unsigned i;
    unsigned char *p = (unsigned char *)&compat;
    for (i = 0; i < sizeof compat; i++)
        p[i] = 0;
    compat.int_enabled = 1;
    compat.int_mask = 0x003FFF01u;      /* OS_IM_ALL */
    for (i = 0; i < OS_NUM_EVENTS; i++)
        events[i].mq = 0;
    retrace.mq = 0;
    timers = 0;
    for (i = 0; i < COMPAT_MAXCONTROLLERS; i++) {
        pads[i].button = 0;
        pads[i].stick_x = pads[i].stick_y = 0;
        pads[i].errnum = 0;
    }
    cart = 0;
    cart_size = 0;
    for (i = 0; i < MAPS; i++)
        maps[i].size = 0;
    compat_block_hook = 0;
    compat_trap_handler = 0;
}

/* Caches: the host's are coherent and its code is not loaded by DMA. */
void osInvalDCache(void *vaddr, int32_t nbytes) { (void)vaddr; (void)nbytes; }
void osInvalICache(void *vaddr, int32_t nbytes) { (void)vaddr; (void)nbytes; }
void osWritebackDCache(void *vaddr, int32_t nbytes) { (void)vaddr; (void)nbytes; }
void osWritebackDCacheAll(void) {}

/* Interrupts: a critical section returns the previous enable state. */
uint32_t __osDisableInt(void) { uint32_t was = compat.int_enabled; compat.int_enabled = 0; return was; }
void __osRestoreInt(uint32_t enabled) { compat.int_enabled = enabled ? 1 : 0; }
OSIntMask osGetIntMask(void) { return compat.int_mask; }
OSIntMask osSetIntMask(OSIntMask mask) { OSIntMask was = compat.int_mask; compat.int_mask = mask; return was; }

/* Time. */
uint32_t osGetCount(void) { return (uint32_t)compat.count; }
OSTime osGetTime(void) { return compat.count; }

/* Messages. The recovered source holds this library routine under the same name,
 * so its copy takes over when both are linked. */
__attribute__((weak)) void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, int32_t count)
{
    mq->mtqueue = mq->fullqueue = 0;
    mq->validCount = 0;
    mq->first = 0;
    mq->msgCount = count;
    mq->msg = msg;
}

static int32_t enqueue(OSMesgQueue *mq, OSMesg msg, int32_t flag, int jam)
{
    uint32_t saved = __osDisableInt();
    if (mq->validCount >= mq->msgCount) {
        /* A full queue blocks the sender on the target. A single-threaded host
         * cannot wait, so a blocking send counts as would-block too. */
        if (flag == OS_MESG_BLOCK)
            compat.would_block++;
        __osRestoreInt(saved);
        return -1;
    }
    if (jam) {
        mq->first = (mq->first + mq->msgCount - 1) % mq->msgCount;
        mq->msg[mq->first] = msg;
    } else {
        mq->msg[(mq->first + mq->validCount) % mq->msgCount] = msg;
    }
    mq->validCount++;
    __osRestoreInt(saved);
    return 0;
}

int32_t osSendMesg(OSMesgQueue *mq, OSMesg msg, int32_t flag) { return enqueue(mq, msg, flag, 0); }
int32_t osJamMesg(OSMesgQueue *mq, OSMesg msg, int32_t flag) { return enqueue(mq, msg, flag, 1); }

int32_t osRecvMesg(OSMesgQueue *mq, OSMesg *msg, int32_t flag)
{
    uint32_t saved;
    if (mq->validCount == 0 && flag == OS_MESG_BLOCK && compat_block_hook)
        compat_block_hook(mq);          /* the host may run other work and deliver events */
    saved = __osDisableInt();
    if (mq->validCount == 0) {
        if (flag == OS_MESG_BLOCK)
            compat.would_block++;
        __osRestoreInt(saved);
        return -1;
    }
    if (msg)
        *msg = mq->msg[mq->first];
    mq->first = (mq->first + 1) % mq->msgCount;
    mq->validCount--;
    __osRestoreInt(saved);
    return 0;
}

void osSetEventMesg(OSEvent e, OSMesgQueue *mq, OSMesg msg)
{
    if (e < OS_NUM_EVENTS) {
        events[e].mq = mq;
        events[e].msg = msg;
    }
}

void compat_raise(OSEvent e)
{
    if (e < OS_NUM_EVENTS && events[e].mq)
        osSendMesg(events[e].mq, events[e].msg, OS_MESG_NOBLOCK);
}

void osViSetEvent(OSMesgQueue *mq, OSMesg msg, uint32_t retrace_count)
{
    retrace.mq = mq;
    retrace.msg = msg;
    retrace.every = retrace.left = retrace_count ? retrace_count : 1;
}

int osSetTimer(OSTimer *t, OSTime countdown, OSTime interval, OSMesgQueue *mq, OSMesg msg)
{
    t->interval = interval;
    t->value = compat.count + (countdown ? countdown : interval);
    t->mq = mq;
    t->msg = msg;
    t->prev = 0;
    t->next = timers;
    if (timers)
        timers->prev = t;
    timers = t;
    return 0;
}

#define COUNTS_PER_FIELD (COMPAT_COUNT_HZ / 60u)    /* NTSC: 781,250 counts per field */

/* Fires every event due in (count, count + counts], endpoint included, in time order.
 * Events due at the same count are all delivered at that instant, in a fixed order:
 * timers first, oldest osSetTimer() first, then the VI field. A periodic timer is
 * rescheduled after it fires, so it fires once per instant. A timer set to expire at
 * the current count fires on the next call, including compat_advance(0). The result
 * depends only on the total advanced: splitting an advance changes nothing. This is a
 * model of the event order, not of hardware timing. */
static void fire_timer(OSTimer *t)
{
    osSendMesg(t->mq, t->msg, OS_MESG_NOBLOCK);
    if (t->interval) {
        t->value += t->interval;
    } else {
        if (t->prev) t->prev->next = t->next; else timers = t->next;
        if (t->next) t->next->prev = t->prev;
        t->next = t->prev = 0;
    }
}

void compat_advance(uint64_t counts)
{
    uint64_t end = compat.count + counts;
    for (;;) {
        OSTimer *t, *oldest;
        uint64_t at = (compat.count / COUNTS_PER_FIELD + 1) * COUNTS_PER_FIELD;
        int field;
        for (t = timers; t; t = t->next)
            if (t->value < at)
                at = t->value;
        if (at < compat.count)
            at = compat.count;          /* a timer that expired at the current count */
        if (at > end)
            break;
        compat.count = at;
        /* Timers due now, oldest first. The list holds the newest first, so walk
         * from the tail; a periodic timer's new value is later, so it is not due again. */
        for (;;) {
            oldest = 0;
            for (t = timers; t; t = t->next)
                if (t->value <= at)
                    oldest = t;
            if (!oldest)
                break;
            fire_timer(oldest);
        }
        field = at != 0 && at % COUNTS_PER_FIELD == 0 && at > compat.last_field;
        if (field) {
            compat.last_field = at;
            compat.vi_frames++;
            if (retrace.mq && --retrace.left == 0) {
                retrace.left = retrace.every;
                osSendMesg(retrace.mq, retrace.msg, OS_MESG_NOBLOCK);
            }
        }
    }
    compat.count = end;
}

/* Video: requests are recorded for the presentation layer. */
void osViSetMode(void *mode) { compat.vi_mode = mode; compat.vi_mode_sets++; }
void osViBlack(uint8_t active) { compat.vi_black = active ? 1 : 0; }
void osViSwapBuffer(void *frame) { compat.vi_frame = frame; compat.vi_swaps++; }
void osViSetSpecialFeatures(uint32_t features) { compat.vi_features = features; }

/* Audio: libultra derives the DAC rate from the NTSC VI clock. */
int32_t osAiSetFrequency(uint32_t frequency)
{
    const uint32_t clock = 48681812u;
    uint32_t dacRate = (uint32_t)(((float)clock / (float)frequency) + 0.5f);
    if (dacRate < 132)
        return -1;
    compat.ai_frequency = clock / (int32_t)dacRate;
    return (int32_t)compat.ai_frequency;
}
uint32_t osAiGetLength(void) { return compat.ai_length; }
int32_t __osAiDeviceBusy(void) { return 0; }
int32_t __osSiDeviceBusy(void) { return 0; }
int32_t __osSpDeviceBusy(void) { return 0; }

/* RSP tasks: recorded; the host's renderer or mixer runs them, then raises OS_EVENT_SP. */
void osSpTaskLoad(void *task) { (void)task; compat.sp_tasks++; }
void osSpTaskStartGo(void *task) { (void)task; }
void osSpTaskYield(void) { compat.sp_yields++; }
uint32_t osSpTaskYielded(void *task) { (void)task; return 0; }

/* Controllers: the host injects pad states; queries complete at once through the SI event. */
void compat_set_pad(int channel, uint16_t buttons, int8_t x, int8_t y)
{
    if (channel >= 0 && channel < COMPAT_MAXCONTROLLERS) {
        pads[channel].button = buttons;
        pads[channel].stick_x = x;
        pads[channel].stick_y = y;
    }
}
int32_t osContStartQuery(OSMesgQueue *mq) { compat.cont_queries++; osSendMesg(mq, 0, OS_MESG_NOBLOCK); return 0; }
void osContGetQuery(OSContStatus *status)
{
    int i;
    for (i = 0; i < COMPAT_MAXCONTROLLERS; i++) {
        status[i].type = 0x0005;        /* CONT_TYPE_NORMAL */
        status[i].status = 0;
        status[i].errnum = 0;
    }
}
void osContGetReadData(OSContPad *pad)
{
    int i;
    for (i = 0; i < (int)compat.cont_channels && i < COMPAT_MAXCONTROLLERS; i++)
        pad[i] = pads[i];
}
int32_t osContSetCh(uint8_t channels)
{
    compat.cont_channels = channels > COMPAT_MAXCONTROLLERS ? COMPAT_MAXCONTROLLERS : channels;
    return 0;
}

/* Cartridge DMA from a host-registered image. */
void compat_set_cart(const uint8_t *image, uint32_t size) { cart = image; cart_size = size; }
int32_t osPiStartDma(OSIoMesg *mb, int32_t priority, int32_t direction, uint32_t dev_addr, void *vaddr,
                     uint32_t nbytes, OSMesgQueue *mq)
{
    uint32_t i, off = dev_addr & 0x0FFFFFFFu;
    (void)priority;
    if (direction != 0 || !cart || off > cart_size || nbytes > cart_size - off)
        return -1;                      /* only reads; out of range fails closed */
    for (i = 0; i < nbytes; i++)
        ((uint8_t *)vaddr)[i] = cart[off + i];
    mb->hdr.retQueue = mq;
    mb->dramAddr = vaddr;
    mb->devAddr = dev_addr;
    mb->size = nbytes;
    compat.pi_dmas++;
    compat.pi_bytes += nbytes;
    osSendMesg(mq, mb, OS_MESG_NOBLOCK);
    return 0;
}

/* Address model: a host pointer has a target address only inside a mapped region. */
int compat_map(void *host, uint32_t target_vaddr, uint32_t size)
{
    int i;
    for (i = 0; i < MAPS; i++)
        if (!maps[i].size) {
            maps[i].host = (uintptr_t)host;
            maps[i].vaddr = target_vaddr;
            maps[i].size = size;
            return 0;
        }
    return -1;
}
uint32_t osVirtualToPhysical(void *vaddr)
{
    uintptr_t p = (uintptr_t)vaddr;
    int i;
    for (i = 0; i < MAPS; i++)
        if (maps[i].size && p - maps[i].host < maps[i].size)
            return (maps[i].vaddr + (uint32_t)(p - maps[i].host)) & 0x1FFFFFFFu;
    compat.unmapped++;
    return 0xFFFFFFFFu;                 /* never a host pointer's low bits */
}

/* sprintf: libultra's integer, character and string conversions. */
static void put(char *out, size_t cap, size_t *n, char c) { if (*n + 1 < cap) out[*n] = c; (*n)++; }

int compat_vformat(char *out, size_t cap, const char *fmt, va_list ap)
{
    size_t n = 0;
    while (*fmt) {
        char digits[32], *s, conv;
        int left = 0, plus = 0, space = 0, alt = 0, zero = 0, width = 0, prec = -1, longs = 0, shorts = 0;
        int len, i, neg = 0, pad, nprefix = 0, base;
        const char *prefix = "";
        uint64_t v = 0;
        if (*fmt != '%') { put(out, cap, &n, *fmt++); continue; }
        fmt++;
        for (;; fmt++) {
            if (*fmt == '-') left = 1; else if (*fmt == '+') plus = 1; else if (*fmt == ' ') space = 1;
            else if (*fmt == '#') alt = 1; else if (*fmt == '0') zero = 1; else break;
        }
        if (*fmt == '*') { width = va_arg(ap, int); if (width < 0) { left = 1; width = -width; } fmt++; }
        else while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        if (*fmt == '.') {
            fmt++;
            prec = 0;
            if (*fmt == '*') { prec = va_arg(ap, int); fmt++; }
            else while (*fmt >= '0' && *fmt <= '9') prec = prec * 10 + (*fmt++ - '0');
        }
        while (*fmt == 'l' || *fmt == 'h') { if (*fmt == 'l') longs++; else shorts++; fmt++; }
        conv = *fmt ? *fmt++ : 0;
        s = digits + sizeof digits;
        len = 0;
        switch (conv) {
        case '%': put(out, cap, &n, '%'); continue;
        case 'c':
            digits[0] = (char)va_arg(ap, int);
            s = digits; len = 1; prec = -1;
            break;
        case 's':
            s = va_arg(ap, char *);
            if (!s) s = "(null)";
            while (s[len] && (prec < 0 || len < prec)) len++;
            prec = -1;
            break;
        case 'd': case 'i': {
            int64_t x = longs >= 2 ? va_arg(ap, long long) : longs ? va_arg(ap, long) : va_arg(ap, int);
            if (shorts == 1) x = (short)x; else if (shorts >= 2) x = (signed char)x;
            neg = x < 0;
            v = neg ? 0 - (uint64_t)x : (uint64_t)x;
            prefix = neg ? "-" : plus ? "+" : space ? " " : "";
            base = 10;
            goto number;
        }
        case 'u': case 'o': case 'x': case 'X':
            v = longs >= 2 ? va_arg(ap, unsigned long long) : longs ? va_arg(ap, unsigned long) : va_arg(ap, unsigned);
            if (shorts == 1) v = (unsigned short)v; else if (shorts >= 2) v = (unsigned char)v;
            base = conv == 'u' ? 10 : conv == 'o' ? 8 : 16;
            if (alt && v && base == 16) prefix = conv == 'x' ? "0x" : "0X";
        number:
            while (v) {
                *--s = (conv == 'X' ? "0123456789ABCDEF" : "0123456789abcdef")[v % (unsigned)base];
                v /= (unsigned)base;
                len++;
            }
            if (prec < 0 && len == 0) { *--s = '0'; len = 1; }
            while (len < prec) { *--s = '0'; len++; }
            if (alt && base == 8 && *s != '0') { *--s = '0'; len++; }
            if (prec >= 0) zero = 0;
            break;
        default:                            /* floating point, %n, %p and anything else: fail closed */
            compat.format_errors++;
            put(out, cap, &n, '?');
            continue;
        }
        nprefix = 0;
        while (prefix[nprefix]) nprefix++;
        pad = width - len - nprefix;
        if (!left && !zero) for (; pad > 0; pad--) put(out, cap, &n, ' ');
        for (i = 0; i < nprefix; i++) put(out, cap, &n, prefix[i]);
        if (!left && zero) for (; pad > 0; pad--) put(out, cap, &n, '0');
        for (i = 0; i < len; i++) put(out, cap, &n, s[i]);
        for (; pad > 0; pad--) put(out, cap, &n, ' ');
    }
    if (cap) out[n < cap ? n : cap - 1] = 0;
    return (int)n;
}

int compat_sprintf(char *out, const char *fmt, ...)
{
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = compat_vformat(out, (size_t)-1 / 2, fmt, ap);   /* unbounded, as the target's */
    va_end(ap);
    return n;
}

int compat_check_layout(void)
{
    int bad = 0;
    bad += sizeof(OSMesgQueue) != 24;
    bad += sizeof(OSTimer) != 32;
    bad += sizeof(OSContStatus) != 4;
    bad += sizeof(OSContPad) != 6;
    bad += sizeof(OSIoMesg) != 24;
    return bad;
}
