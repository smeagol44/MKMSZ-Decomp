#include "sequence.h"

extern unsigned char field_800BC9C8;
extern unsigned char field_800BC9C9;

void func_80084BD4(SequenceTrack *unused) {}

void func_80084BDC(SequenceTrack *unused) {}

void func_80084BE4(SequenceTrack *track)
{
    unsigned char level = track->command[1];
    track->level = level;
    field_800BC9C8 = level;
}

void func_80084C00(SequenceTrack *track)
{
    unsigned char value = track->command[1];
    track->fieldE = value;
    field_800BC9C9 = value;
}

void func_80084C1C(SequenceTrack *unused) {}

void func_80084C24(SequenceTrack *unused) {}

void func_80084C2C(SequenceTrack *unused) {}

void func_80084C34(SequenceTrack *unused) {}

void func_80084C3C(SequenceTrack *unused) {}
