#include "pad_motor.h"

extern PadByte __osContAddressCrc(unsigned short block);
extern int __osContRamWrite(Queue *, int, unsigned short, PadByte *, int);
extern int __osContRamRead(Queue *, int, unsigned short, PadByte *);

static __inline__ void pack_command(int channel, PadPif *pif, PadByte *source)
{
    PadPif *packet_buffer = pif;
    PulsePacket packet;
    int i;
    PadByte *cursor = (PadByte *)pif;

    for (i = 14; i >= 0; --i)
        packet_buffer->words[i] = 0;
    packet_buffer->words[15] = 1;

    packet.lead = 0xFF;
    packet.outgoing = 35;
    packet.incoming = 1;
    packet.command = 3;
    packet.address = 0xC000 | __osContAddressCrc(0x600);
    packet.crc = 0xFF;
    for (i = 0; i < 32; ++i)
        packet.bytes[i] = *source++;
    if (channel)
        for (i = 0; i < channel; ++i)
            *cursor++ = 0;
    /* The final byte of the 40-byte copy is tail padding. It is
     * outside both the command payload and the one-byte reply. */
    __builtin_memcpy(cursor, &packet, sizeof(packet));
    cursor[sizeof(packet)] = 0xFE;
}

int pad_prepare_pulses(Queue *queue, PadDevice *device, int channel)
{
    PadByte block[32];
    int i, result;
    int selected;

    device->queue = queue;
    device->channel = channel;
    device->state = 0;
    device->bank = 0x80;
    selected = 0x80;
    for (i = 31; i >= 0; --i)
        block[i] = selected;

    /* Retry status 2 on a write once. The same read status becomes 4. */
    result = __osContRamWrite(queue, channel, 0x400, block, 0);
    if (result == 2)
        result = __osContRamWrite(queue, channel, 0x400, block, 0);
    if (result)
        return result;
    result = __osContRamRead(queue, channel, 0x400, block);
    if (result == 2)
        result = 4;
    if (result)
        return result;
    if (block[31] != 0x80)
        return 11;
    for (i = 0; i < 32; ++i) {
        pad_start_bytes[i] = 1;
        pad_stop_bytes[i] = 0;
    }
    pack_command(channel, &pad_start_commands[channel], pad_start_bytes);
    pack_command(channel, &pad_stop_commands[channel], pad_stop_bytes);
    return 0;
}
