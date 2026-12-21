#include "pad_device.h"

extern int __osPfsSelectBank(PadDevice *);
extern int __osIdCheckSum(PadId *, unsigned short *, unsigned short *);
extern int __osCheckPackId(PadDevice *, PadId *);
extern int __osRepairPackId(PadDevice *, PadId *, PadId *);
extern int __osContRamRead(Queue *, int, unsigned short, PadByte *);
extern int osPfsChecker(PadDevice *);

int pad_open_pak(Queue *queue, PadDevice *device, int channel)
{
    PadId original, repaired;
    unsigned short sum, inverse;
    PadId *id;
    PadByte *cursor;
    int i, result;

    /* The first checksum uses the 32 bytes already at sp+0x10.
     * No card read initializes this local before the comparison. */
    __asm__ __volatile__("" : "=m"(original));
    si_acquire_access();
    result = pad_probe_port(queue, channel);
    si_release_access();
    if (result)
        return result;
    device->queue = queue;
    device->channel = channel;
    device->state = 0;
    device->bank = 0;
    result = __osPfsSelectBank(device);
    if (result)
        return result;

    __osIdCheckSum(&original, &sum, &inverse);
    id = &original;
    if (original.sum != sum || original.inverse != inverse) {
        result = __osCheckPackId(device, id);
        if (result)
            return result;
    }
    if (!(id->flags & 1)) {
        result = __osRepairPackId(device, id, &repaired);
        if (result)
            return result;
        id = &repaired;
        if (!(id->flags & 1))
            return 11;
    }
    i = 0;
    cursor = (PadByte *)id;
    for (; i < 32; ++i)
        device->id[i] = *cursor++;
    device->version = id->version;
    device->banks = id->banks;
    device->firstPage = device->banks * 2 + 3;
    device->directoryCount = 16;
    device->inodeBlock = 8;
    device->mirrorBlock = 8 * (1 + device->banks);
    device->directoryBlock = device->mirrorBlock + 8 * device->banks;

    result = __osContRamRead(device->queue, device->channel, 7, device->label);
    if (result)
        return result;
    result = osPfsChecker(device);
    device->state |= 1;
    return result;
}
