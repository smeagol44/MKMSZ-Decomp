#include "pi_device.h"

enum {
    DRIVE_DATA = 0x40000000,
    DRIVE_SECOND = 0x10000000,
    DRIVE_MECHANISM_ERROR = 0x8000000,
    DRIVE_RESET = 0x2000000
};

enum {
    ERROR_NONE = 0,
    ERROR_BAD_COMMAND = 4,
    ERROR_MECHANISM = 22,
    ERROR_UNREADABLE = 23,
    ERROR_SECTOR_COUNT = 24,
    ERROR_BUSY = 29
};

/* A block has 85 data sectors. The check data follows as sector 88. */
enum { DATA_SECTORS = 85, CHECK_SECTOR = 88, CORRECTABLE = 4 };

#define WAIT_FOR_PI(status) \
    status = PI_WORD(PI_STATUS); \
    while (status & 3) \
        status = PI_WORD(PI_STATUS)

/* Advance the disk transfer by one sector. Returns 1 when the interrupt
 * was handled, 0 when the drive only reported a reset. */
int __osLeoInterrupt(void)
{
    volatile unsigned status;
    unsigned drive, control;
    DiskTransfer *transfer = &__osDiskHandle->transfer;
    DiskBlock *block = &transfer->blocks[transfer->block];

    status = PI_WORD(PI_STATUS);
    if (status & 1) {
        block->error = ERROR_BUSY;
        __OSGlobalIntMask &= ~0x800;
        __osLeoResume();
        return 1;
    }
    WAIT_FOR_PI(status);
    drive = PI_WORD(DISK_STATUS);
    if (drive & DRIVE_RESET) {
        WAIT_FOR_PI(status);
        PI_WORD(DISK_CONTROL) = transfer->control | 0x1000000;
        block->error = ERROR_NONE;
        return 0;
    }
    if (transfer->command == DISK_IDLE)
        return 1;
    if (drive & DRIVE_MECHANISM_ERROR) {
        WAIT_FOR_PI(status);
        drive = PI_WORD(DISK_STATUS);
        block->error = ERROR_MECHANISM;
        __osLeoResume();
        PI_WORD(PI_STATUS) = 2;
        __OSGlobalIntMask |= 0x100401;
        return 1;
    }

    if (transfer->command == DISK_WRITE) {
        if (!(drive & DRIVE_DATA)) {
            if (transfer->sector + 1 != transfer->mode * DATA_SECTORS) {
                block->error = ERROR_SECTOR_COUNT;
                __osLeoAbnormalResume();
                return 1;
            }
            PI_WORD(PI_STATUS) = 2;
            __OSGlobalIntMask |= 0x100401;
            block->error = ERROR_NONE;
            __osLeoResume();
            return 1;
        }
        block->dram += block->sector_bytes;
        ++transfer->sector;
        osEPiRawStartDma(__osDiskHandle, 1, 0x5000400, block->dram, block->sector_bytes);
        return 1;
    }

    if (transfer->command == DISK_READ) {
        if (transfer->mode == 3) {
            if ((int)block->bad_sectors + 17 < transfer->sector) {
                block->error = ERROR_NONE;
                __osLeoAbnormalResume();
                return 1;
            }
            if (!(drive & DRIVE_DATA)) {
                block->error = ERROR_UNREADABLE;
                __osLeoAbnormalResume();
                return 1;
            }
        } else {
            block->dram += block->sector_bytes;
        }
        control = PI_WORD(DISK_CONTROL);
        if ((control & 0x600000) == 0x600000 || control & 0x2000000) {
            if (block->bad_sectors >= CORRECTABLE) {
                if (transfer->mode != 3 || transfer->sector > 82) {
                    block->error = ERROR_UNREADABLE;
                    __osLeoAbnormalResume();
                    return 1;
                }
            } else {
                block->bad_sector[block->bad_sectors] = transfer->sector + 1;
            }
            ++block->bad_sectors;
        }
        if (drive & DRIVE_SECOND) {
            if (transfer->sector + 1 != CHECK_SECTOR) {
                block->error = ERROR_SECTOR_COUNT;
                __osLeoAbnormalResume();
            }
            if (transfer->mode == 2 && transfer->block == 0) {
                transfer->block = 1;
                transfer->sector = -1;
                transfer->blocks[1].dram -= transfer->blocks[1].sector_bytes;
                block->error = ERROR_MECHANISM;
            } else {
                PI_WORD(PI_STATUS) = 2;
                __OSGlobalIntMask |= 0x100401;
                transfer->command = DISK_IDLE;
                block->error = ERROR_NONE;
            }
            osEPiRawStartDma(__osDiskHandle, 0, 0x5000000, block->second, block->sector_bytes * 4);
            return 1;
        }
        if (transfer->sector == -1 && transfer->mode == 2 && transfer->block == 1) {
            DiskBlock *first = &transfer->blocks[0];
            if (first->bad_sectors == 0) {
                unsigned *check = (unsigned *)first->second;
                if (check[0] | check[1] | check[2] | check[3]) {
                    first->error = ERROR_SECTOR_COUNT;
                    __osLeoAbnormalResume();
                    return 1;
                }
            }
            first->error = ERROR_NONE;
            __osLeoResume();
        }
        ++transfer->sector;
        if (drive & DRIVE_DATA) {
            if (transfer->sector >= DATA_SECTORS) {
                block->error = ERROR_SECTOR_COUNT;
                __osLeoAbnormalResume();
                return 1;
            }
            osEPiRawStartDma(__osDiskHandle, 0, 0x5000400, block->dram, block->sector_bytes);
            block->error = ERROR_NONE;
            return 1;
        }
        if (transfer->sector < DATA_SECTORS) {
            block->error = ERROR_SECTOR_COUNT;
            __osLeoAbnormalResume();
        }
        return 1;
    }

    block->error = ERROR_BAD_COMMAND;
    __osLeoAbnormalResume();
    return 1;
}
