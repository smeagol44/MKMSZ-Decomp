#ifndef MKMSZ_PI_DEVICE_H
#define MKMSZ_PI_DEVICE_H

#include "message_queue.h"

/* Progress of a disk transfer. The manager thread fills it and the
 * interrupt handler advances it sector by sector. */
typedef struct {
    unsigned error, dram, second, sector_bytes, bad_sectors;
    int bad_sector[4];
} DiskBlock;

typedef struct {
    unsigned command;
    unsigned short mode, block;
    int sector;
    unsigned device_address, control, sequence;
    DiskBlock blocks[2];
} DiskTransfer;

/* One device on the parallel interface. The four timing bytes go to the
 * domain registers PI + 24 (latency), + 28 (pulse), + 2C (page) and
 * + 30 (release). */
typedef struct PiDevice {
    struct PiDevice *next;
    unsigned char type, latency, page, release, pulse, domain;
    unsigned base, speed;
    DiskTransfer transfer;
} PiDevice;

typedef char check_pi_device[sizeof(void *) != 4 || (sizeof(DiskBlock) == 0x24 &&
    sizeof(DiskTransfer) == 0x60 && sizeof(PiDevice) == 0x74) ? 1 : -1];

enum { PI_DEVICE_DISK = 2 };

/* Registers of the disk drive and of the parallel interface. */
#define PI_WORD(address) (*(volatile unsigned *)(address))
#define PI_STATUS 0xA4600010
#define DISK_STATUS 0xA5000508
#define DISK_CONTROL 0xA5000510

extern PiDevice *field_800A8F9C;
extern unsigned func_8008EAB0(void);
extern void func_8008EAD0(unsigned);
extern void func_8008E4B0(void *, int);

/* The open disk device and the set of enabled interrupts. */
extern PiDevice *field_8010BCEC;
extern unsigned field_800A8FD0;
extern void __osLeoResume(void);
extern int osEPiRawStartDma(PiDevice *device, int direction, unsigned address, unsigned dram,
                            unsigned bytes);
extern void disk_stop_transfer(void);

enum {
    DISK_WRITE = 1,
    DISK_READ = 0,
    DISK_IDLE = 2
};

#endif
