#include "sequence.h"

/* The same 20-byte payload as StageSound. The selector controls
 * field access here, not how many bytes the queue copies. */
typedef struct {
    unsigned flags;
    unsigned char level, field5;
    short field6, field8;
    unsigned char selector, fieldB;
    unsigned short rate;
    unsigned char padE[2];
    unsigned offset;
} TrackParams;

typedef void (*TrackChange)(SequenceTrack *, int);
extern void func_80082B38(SequenceTrack *, int, TrackChange);
extern void func_80082B7C(SequenceTrack *, TrackParams *);
extern void func_80082DE8(SequenceTrack *, TrackParams *);
extern int func_80083CBC(void), func_80083CC4(short, short, short);
extern SequenceSlot *func_80081760(int id);
extern SequenceTrack *func_800817C0(int id, int index);
extern void func_800829C0(SequenceTrack *, int);
extern void func_80082A24(SequenceTrack *, int);
extern void func_80082A88(SequenceTrack *, int);
extern void func_80082AE0(SequenceTrack *, int);
extern void func_80080ADC(SequenceTrack *, TrackParams *);
extern void func_80080DC8(int, TrackParams *);
extern void func_800834BC(int, int, int, TrackChange);
