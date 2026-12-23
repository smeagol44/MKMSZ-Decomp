#ifndef MKMSZ_PAD_PIF_H
#define MKMSZ_PAD_PIF_H

#include "pad_query.h"
#include "si_access.h"

typedef unsigned char PadByte;

typedef struct {
    PadByte dummy, outgoing, incoming, command;
    unsigned short buttons;
    signed char stickX, stickY;
} PadRead;

typedef struct {
    PadByte dummy, outgoing, incoming, command;
    PadByte low, high, status, pad;
} PadStatus;

typedef union {
    unsigned words[16];
    PadByte bytes[64];
    PadRead reads[8];
    PadStatus queries[8];
} PadPif;
typedef char check_pad_packets[(sizeof(PadRead) == 8 && sizeof(PadStatus) == 8 &&
                               sizeof(PadPif) == 64) ? 1 : -1];

extern PadPif __osContPifRam;
extern PadByte __osMaxControllers, __osContLastCmd;
extern void __osSiGetAccess(void), __osSiRelAccess(void);
extern int __osSiRawStartDma(int direction, void *buffer);
extern void __osContGetInitData(PadByte *present, PadQuery *ports);
extern void __osPackRequestData(PadByte command);
extern void __osPackReadData(void);

#endif
