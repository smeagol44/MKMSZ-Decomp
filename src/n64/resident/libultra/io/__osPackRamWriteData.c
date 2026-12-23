#include "pad_motor.h"

extern PadByte __osContAddressCrc(unsigned short block);

void __osPackRamWriteData(int channel, unsigned short block, PadByte *source)
{
    PulsePacket packet;
    int i;
    PadByte *cursor = __osPfsPifRam.bytes;

    for (i = 15; i >= 0; --i)
        __osPfsPifRam.words[i] = 0;
    __osPfsPifRam.words[15] = 1;
    packet.lead = 0xFF;
    packet.outgoing = 35;
    packet.incoming = 1;
    packet.command = 3;
    packet.address = (block << 5) | __osContAddressCrc(block);
    packet.crc = 0xFF;
    for (i = 0; i < 32; ++i)
        packet.bytes[i] = *source++;
    if (channel)
        for (i = 0; i < channel; ++i)
            *cursor++ = 0;
    /* The transfer includes the untouched padding byte after crc. */
    __builtin_memcpy(cursor, &packet, sizeof(packet));
    cursor[sizeof(packet)] = 0xFE;
}
