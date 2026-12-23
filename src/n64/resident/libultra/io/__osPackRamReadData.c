#include "pad_motor.h"

extern PadByte __osContAddressCrc(unsigned short block);

void __osPackRamReadData(int channel, unsigned short block)
{
    PulsePacket packet;
    int i;
    int empty_byte;
    PadByte *cursor = __osPfsPifRam.bytes;

    for (i = 15; i >= 0; --i)
        __osPfsPifRam.words[i] = 0;
    __osPfsPifRam.words[15] = 1;
    packet.lead = 0xFF;
    packet.outgoing = 3;
    packet.incoming = 33;
    packet.command = 2;
    packet.address = (block << 5) | __osContAddressCrc(block);
    packet.crc = 0xFF;
    empty_byte = 0xFF;
    for (i = 31; i >= 0; --i)
        packet.bytes[i] = empty_byte;
    if (channel)
        for (i = 0; i < channel; ++i)
            *cursor++ = 0;
    /* The transfer includes the untouched padding byte after crc. */
    __builtin_memcpy(cursor, &packet, sizeof(packet));
    cursor[sizeof(packet)] = 0xFE;
}
