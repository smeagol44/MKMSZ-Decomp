#include "pad_motor.h"

int osMotorStop(PadDevice *device)
{
    PadByte *cursor = pad_response.bytes;
    PulsePacket packet;
    int i, error;

    __osSiGetAccess();
    pad_command = 3;
    __osSiRawStartDma(1, &pad_stop_commands[device->channel]);
    osRecvMesg(device->queue, 0, 1);
    __osSiRawStartDma(0, pad_response.bytes);
    osRecvMesg(device->queue, 0, 1);

    if (device->channel)
        for (i = 0; i < device->channel; i++)
            cursor++;
    __builtin_memcpy(&packet, cursor, sizeof(packet));
    error = (packet.incoming & 0xC0) >> 4;
    if (!error && packet.crc != 0)
        error = 4;
    __osSiRelAccess();
    return error;
}
