#include "sequence.h"

extern unsigned char field_800BC9C8;
extern unsigned char field_800BC9C9;

void wess_idle_command_10_stub(SequenceTrack *unused) {}

void wess_idle_command_11_stub(SequenceTrack *unused) {}

void wess_store_level(SequenceTrack *track)
{
    unsigned char level = track->command[1];
    track->level = level;
    field_800BC9C8 = level;
}

void wess_store_pan(SequenceTrack *track)
{
    unsigned char value = track->command[1];
    track->pan = value;
    field_800BC9C9 = value;
}

void wess_idle_sustain_stub(SequenceTrack *unused) {}

void wess_idle_command_15_stub(SequenceTrack *unused) {}

void wess_idle_command_16_stub(SequenceTrack *unused) {}

void wess_idle_note_on_stub(SequenceTrack *unused) {}

void wess_idle_note_off_stub(SequenceTrack *unused) {}
