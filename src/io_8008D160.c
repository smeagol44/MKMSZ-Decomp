#include "pad_motor.h"

int pad_start_pulse(PadDevice *device)
{
    PadByte *cursor = pad_response.bytes;
    PulsePacket packet;
    int i, error;

    si_acquire_access();
    pad_command = 3;
    si_begin_transfer(1, &pad_start_commands[device->channel]);
    osRecvMesg(device->queue, 0, 1);
    si_begin_transfer(0, pad_response.bytes);
    osRecvMesg(device->queue, 0, 1);

    if (device->channel)
        for (i = 0; i < device->channel; i++)
            cursor++;
    __builtin_memcpy(&packet, cursor, sizeof(packet));
    error = (packet.incoming & 0xC0) >> 4;
    if (!error && packet.crc != 0xEB)
        error = 4;
    si_release_access();
    return error;
}
