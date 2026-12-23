#include "sequence.h"

/* Each table entry has its own address. Only shutdown receives the state. */
void wess_event_shutdown_stub(SequenceState *unused) {}

void wess_idle_poll_stub(SequenceTrack *unused) {}

void wess_idle_slot_3_stub(int unused) {}

void wess_idle_slot_4_stub(int unused) {}
