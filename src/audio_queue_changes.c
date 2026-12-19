#include "track_params.h"

void func_8008311C(SequenceTrack *track, int value)
{
    track->command[0] = 18;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command18(track);
}

void func_80083174(int id, int index, unsigned char value)
{
    func_800834BC(id, index, value, func_8008311C);
}

void func_800831A0(int id, int index, short value)
{
    func_800834BC(id, index, value, func_80082A24);
}

void func_800831D0(SequenceTrack *track, int value)
{
    track->command[0] = 10;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command10(track);
}

void func_80083228(int id, int index, unsigned char value)
{
    func_800834BC(id, index, value, func_800831D0);
}

void func_80083254(SequenceTrack *track, int value)
{
    track->command[0] = 11;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command11(track);
}

void func_800832AC(int id, int index, unsigned char value)
{
    func_800834BC(id, index, value, func_80083254);
}

void func_800832D8(int id, int index, unsigned char value)
{
    func_800834BC(id, index, value, func_80082A88);
}

void func_80083304(int id, int index, unsigned char value)
{
    func_800834BC(id, index, value, func_80082AE0);
}

void func_80083330(SequenceTrack *track, int value)
{
    track->command[0] = 14;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command14(track);
}

void func_80083388(int id, int index, unsigned char value)
{
    func_800834BC(id, index, value, func_80083330);
}

void func_800833B4(SequenceTrack *track, int value)
{
    track->command[0] = 15;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command15(track);
}

void func_8008340C(int id, int index, unsigned char value)
{
    func_800834BC(id, index, value, func_800833B4);
}

void func_80083438(SequenceTrack *track, int value)
{
    track->command[0] = 16;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command16(track);
}

void func_80083490(int id, int index, unsigned char value)
{
    func_800834BC(id, index, value, func_80083438);
}
