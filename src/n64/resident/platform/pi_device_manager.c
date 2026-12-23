#include "pi_device.h"

enum {
    REQUEST_CART_READ = 11,
    REQUEST_CART_WRITE = 12,
    REQUEST_DEVICE_READ = 15,
    REQUEST_DEVICE_WRITE = 16,
    REQUEST_PING = 10
};

typedef struct {
    unsigned short type;
    unsigned char priority, status;
    Queue *reply;
    void *dram;
    unsigned address, bytes;
    PiDevice *device;
} PiRequest;

typedef struct {
    int active;
    void *thread;
    Queue *requests, *interrupts, *access;
    int (*start_cartridge)(int direction, unsigned address, void *dram, unsigned bytes);
    int (*start_device)(PiDevice *device, int direction, unsigned address, void *dram,
                        unsigned bytes);
} PiManager;

extern int osSendMesg(Queue *queue, void *message, int wait);
extern int osRecvMesg(Queue *queue, void *message, int wait);
extern void osYieldThread(void);
extern void __osResetGlobalIntMask(unsigned mask), __osSetGlobalIntMask(unsigned mask);
extern int pi_write_device_word(PiDevice *device, unsigned address, unsigned value);
extern int pi_read_device_word(PiDevice *device, unsigned address, unsigned *out);

void pi_manage_devices(PiManager *manager)
{
    PiRequest *request = 0;
    void *access, *interrupt;
    unsigned status;
    DiskTransfer *transfer;
    DiskBlock *block;
    int result, pending;

    for (;;) {
        osRecvMesg(manager->requests, &request, 1);
        if (request->device && request->device->type == PI_DEVICE_DISK
            && (request->device->transfer.command == 0 || request->device->transfer.command == 1)) {
            transfer = &request->device->transfer;
            block = &transfer->blocks[transfer->block];
            transfer->sector = -1;
            if (transfer->mode != 3)
                block->dram -= block->sector_bytes;
            pending = transfer->mode == 2 && request->device->transfer.command == 0;
            osRecvMesg(manager->access, &access, 1);
            __osResetGlobalIntMask(0x100401);
            pi_write_device_word(request->device, 0x5000510, transfer->control | 0x80000000);
        next_block:
            osRecvMesg(manager->interrupts, &interrupt, 1);
            transfer = &request->device->transfer;
            block = &transfer->blocks[transfer->block];
            if (block->error == 0x1D) {
                pi_write_device_word(request->device, 0x5000510, transfer->control | 0x10000000);
                pi_write_device_word(request->device, 0x5000510, transfer->control);
                pi_read_device_word(request->device, 0x5000508, &status);
                if (status & 0x2000000)
                    pi_write_device_word(request->device, 0x5000510, transfer->control | 0x1000000);
                block->error = 4;
                PI_WORD(PI_STATUS) = 2;
                __osSetGlobalIntMask(0x100C01);
            }
            osSendMesg(request->reply, request, 0);
            if (pending == 1 && request->device->transfer.blocks[0].error == 0) {
                pending = 0;
                goto next_block;
            }
            osSendMesg(manager->access, 0, 0);
            if (request->device->transfer.block == 1)
                osYieldThread();
        } else {
            switch (request->type) {
            case REQUEST_CART_READ:
                osRecvMesg(manager->access, &access, 1);
                result = manager->start_cartridge(0, request->address, request->dram, request->bytes);
                break;
            case REQUEST_CART_WRITE:
                osRecvMesg(manager->access, &access, 1);
                result = manager->start_cartridge(1, request->address, request->dram, request->bytes);
                break;
            case REQUEST_DEVICE_READ:
                osRecvMesg(manager->access, &access, 1);
                result = manager->start_device(request->device, 0, request->address, request->dram,
                                               request->bytes);
                break;
            case REQUEST_DEVICE_WRITE:
                osRecvMesg(manager->access, &access, 1);
                result = manager->start_device(request->device, 1, request->address, request->dram,
                                               request->bytes);
                break;
            case REQUEST_PING:
                osSendMesg(request->reply, request, 0);
                result = -1;
                break;
            default:
                result = -1;
                break;
            }
            if (result == 0) {
                osRecvMesg(manager->interrupts, &interrupt, 1);
                osSendMesg(request->reply, request, 0);
                osSendMesg(manager->access, 0, 0);
            }
        }
    }
}
