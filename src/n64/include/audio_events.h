#include "track_params.h"

extern SequenceState *wess_driver_state;
extern SequenceSlot *wess_slots;
extern SequenceTrack *wess_tracks;
extern unsigned char *wess_decode_delta(unsigned char *, unsigned *);

#define EVENT_SHORT(p, i) (((p)[(i) + 1] << 8) | (p)[i])

extern unsigned char field_800A80A0[];
extern void (*field_800A813C[])(SequenceTrack *);
