#include "track_params.h"

extern SequenceState *field_800A8190;
extern SequenceSlot *field_800A818C;
extern SequenceTrack *field_800A8188;
extern unsigned char *wess_decode_delta(unsigned char *, unsigned *);

#define EVENT_SHORT(p, i) (((p)[(i) + 1] << 8) | (p)[i])

extern unsigned char field_800A80A0[];
extern void (*field_800A813C[])(SequenceTrack *);
