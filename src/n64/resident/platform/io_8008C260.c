#include "pad_device.h"

typedef union {
    unsigned short raw;
    struct { PadByte bank, page; } part;
} PakPage;

typedef struct {
    PadByte prefix[6];
    PakPage first;
    PadByte flags, rest[23];
} PakEntry;

typedef struct { PakPage next[128]; } PakInode;
typedef char check_pak_layout[sizeof(PakEntry) == 32 && sizeof(PakInode) == 256 ? 1 : -1];

extern int __osCheckId(PadDevice *);
extern int __osPfsSelectBank(PadDevice *);
extern int __osPfsRWInode(PadDevice *, PakInode *, PadByte, PadByte);
extern int __osContRamRead(Queue *, int, unsigned short, PadByte *);
extern int __osContRamWrite(Queue *, int, unsigned short, PadByte *, int);

/* The minimum is compared against the combined bank/page halfword. */
#define VALID_PAGE(d, p) ((p).raw >= (d)->firstPage && (p).part.bank < (d)->banks && \
                          (p).part.page > 0 && (p).part.page < 128)

static __inline__ int next_page(PadDevice *device, PakInode *inode, PakPage *page, PadByte *bank)
{
    int result;

    if (page->part.bank != *bank) {
        *bank = page->part.bank;
        result = __osPfsRWInode(device, inode, 0, *bank);
        if (result)
            return result;
    }
    *page = inode->next[page->part.page];
    if (!VALID_PAGE(device, *page)) {
        if (page->raw == 1)
            return 5;
        else
            return 3;
    }
    return 0;
}

int osPfsReadWriteFile(PadDevice *device, int file, PadByte write, int offset, int size, PadByte *data)
{
    PakEntry entry;
    PakInode inode;
    struct { PadByte bank; PakPage page; } cache;
    int result, block, skip;
    PadByte *cursor;
    int count;

    if (file >= device->directoryCount || file < 0)
        return 5;
    if (size <= 0 || size % 32)
        return 5;
    if (offset < 0 || offset % 32)
        return 5;
    if (!(device->state & 1))
        return 5;
    if (__osCheckId(device) == 2)
        return 2;
    if (device->bank != 0) {
        device->bank = 0;
        result = __osPfsSelectBank(device);
        if (result)
            return result;
    }
    result = __osContRamRead(device->queue, device->channel, device->directoryBlock + file,
                             (PadByte *)&entry);
    if (result)
        return result;
    if (!VALID_PAGE(device, entry.first)) {
        if (entry.first.raw == 1)
            return 5;
        else
            return 3;
    }
    if (!write && !(entry.flags & 2))
        return 6;

    /* No valid bank equals FF. A successful first traversal must
     * load its inode before indexing it. Retain it within the bank. */
    cache.bank = 0xFF;
    skip = offset / 32;
    cache.page = entry.first;
    while (skip >= 8) {
        result = next_page(device, &inode, &cache.page, &cache.bank);
        if (result)
            return result;
        skip -= 8;
    }
    count = size / 32;
    cursor = data;
    while (count > 0) {
        if (skip == 8) {
            result = next_page(device, &inode, &cache.page, &cache.bank);
            if (result)
                return result;
            skip = 0;
        }
        if (device->bank != cache.page.part.bank) {
            device->bank = cache.page.part.bank;
            result = __osPfsSelectBank(device);
            if (result)
                return result;
        }
        block = cache.page.part.page * 8 + skip;
        if (!write)
            result = __osContRamRead(device->queue, device->channel, block, cursor);
        else
            result = __osContRamWrite(device->queue, device->channel, block, cursor, 0);
        if (result)
            return result;
        cursor += 32;
        count--;
        skip++;
    }
    /* Only mode one publishes bit 1 after every data write succeeds. */
    if (write == 1 && !(entry.flags & 2)) {
        entry.flags |= 2;
        device->bank = 0;
        result = __osPfsSelectBank(device);
        if (result)
            return result;
        result = __osContRamWrite(device->queue, device->channel, device->directoryBlock + file,
                                  (PadByte *)&entry, 0);
        if (result)
            return result;
    }
    return 0;
}
