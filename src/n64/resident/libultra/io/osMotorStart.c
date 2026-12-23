#include "pad_motor.h"

int osMotorStart(PadDevice *device)
{
    PadByte *cursor = __osPfsPifRam.bytes;
    PulsePacket packet;
    int i, error;

    __osSiGetAccess();
    __osContLastCmd = 3;
    __osSiRawStartDma(1, &_MotorStartData[device->channel]);
    osRecvMesg(device->queue, 0, 1);
    __osSiRawStartDma(0, __osPfsPifRam.bytes);
    osRecvMesg(device->queue, 0, 1);

    if (device->channel)
        for (i = 0; i < device->channel; i++)
            cursor++;
    __builtin_memcpy(&packet, cursor, sizeof(packet));
    error = (packet.incoming & 0xC0) >> 4;
    if (!error && packet.crc != 0xEB)
        error = 4;
    __osSiRelAccess();
    return error;
}
