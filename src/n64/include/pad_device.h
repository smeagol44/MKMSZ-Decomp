#ifndef MKMSZ_PAD_DEVICE_H
#define MKMSZ_PAD_DEVICE_H
#include "pad_pif.h"

typedef struct {
    PadByte unknown[24];
    unsigned short flags;
    PadByte banks, version;
    unsigned short sum, inverse;
} PadId;

/* Prefix view through byte 0x65 only. The allocation extent is unknown. */
typedef struct PadDevice {
    int state;
    Queue *queue;
    int channel;
    PadByte id[32], label[32];
    int version, directoryCount, inodeBlock, mirrorBlock, directoryBlock, firstPage;
    PadByte banks, bank;
} PadDevice;
typedef char check_pad_id[sizeof(PadId) == 32 ? 1 : -1];

extern int __osPfsGetStatus(Queue *queue, int channel);
extern int osPfsInitPak(Queue *queue, PadDevice *device, int channel);
extern int osPfsReadWriteFile(PadDevice *, int, PadByte, int, int, PadByte *);

#endif
