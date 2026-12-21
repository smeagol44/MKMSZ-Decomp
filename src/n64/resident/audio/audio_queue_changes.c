#include "track_params.h"

void wess_apply_note_off(SequenceTrack *track, int value)
{
    track->command[0] = WESS_NOTE_OFF;
    track->command[1] = value;
    field_800A7FD0[track->driver]->noteOff(track);
}

void wess_queue_note_off(int handle, int index, unsigned char value)
{
    wess_queue_track_change(handle, index, value, wess_apply_note_off);
}

void wess_queue_pitch_bend(int handle, int index, short value)
{
    wess_queue_track_change(handle, index, value, wess_apply_bend_command);
}

void wess_apply_command_10(SequenceTrack *track, int value)
{
    track->command[0] = 10;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command10(track);
}

void wess_queue_command_10(int handle, int index, unsigned char value)
{
    wess_queue_track_change(handle, index, value, wess_apply_command_10);
}

void wess_apply_command_11(SequenceTrack *track, int value)
{
    track->command[0] = 11;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command11(track);
}

void wess_queue_command_11(int handle, int index, unsigned char value)
{
    wess_queue_track_change(handle, index, value, wess_apply_command_11);
}

void wess_queue_track_level(int handle, int index, unsigned char value)
{
    wess_queue_track_change(handle, index, value, wess_apply_level_command);
}

void wess_queue_track_pan(int handle, int index, unsigned char value)
{
    wess_queue_track_change(handle, index, value, wess_apply_pan_command);
}

void wess_apply_sustain(SequenceTrack *track, int value)
{
    track->command[0] = WESS_SUSTAIN;
    track->command[1] = value;
    field_800A7FD0[track->driver]->setSustain(track);
}

void wess_queue_sustain(int handle, int index, unsigned char value)
{
    wess_queue_track_change(handle, index, value, wess_apply_sustain);
}

void wess_apply_command_15(SequenceTrack *track, int value)
{
    track->command[0] = 15;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command15(track);
}

void wess_queue_command_15(int handle, int index, unsigned char value)
{
    wess_queue_track_change(handle, index, value, wess_apply_command_15);
}

void wess_apply_command_16(SequenceTrack *track, int value)
{
    track->command[0] = 16;
    track->command[1] = value;
    field_800A7FD0[track->driver]->command16(track);
}

void wess_queue_command_16(int handle, int index, unsigned char value)
{
    wess_queue_track_change(handle, index, value, wess_apply_command_16);
}
