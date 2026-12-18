#include "track_params.h"

typedef struct {
    unsigned char kind, field1;
    short field2, field4;
    unsigned char level, field7, field8, mask;
    short factor, rate, fieldE;
    unsigned length;
} TrackHeader;

typedef struct {
    TrackHeader *header;
    unsigned *field4;
    unsigned char *stream;
} TrackEntry;

typedef struct {
    short count;
    unsigned char encoding, pad3;
    unsigned length, offset;
    TrackEntry *tracks;
} SequenceEntry;

extern void func_8007E90C(SequenceTrack *, TrackEntry *, TrackParams *);
extern void func_8007EBD8(SequenceTrack *, TrackEntry *);
