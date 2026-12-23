#include "pad_device.h"

enum { PAGE_LAST = 1, PAGE_FREE = 3, PAK_CORRUPT = 3 };

/* A link names the next page of a file, in any bank. Small values are
 * markers instead. */
typedef union {
    struct {
        PadByte bank, page;
    } at;
    unsigned short value;
} PageLink;

typedef struct {
    PageLink page[128];
} PageLinks;

/* Bank 0 reserves its first pages, the other banks only page 0. */
#define FIRST_DATA_PAGE(device, bank) ((bank) > 0 ? 1 : (device)->firstPage)

extern int __osBlockSum(PadDevice *device, PadByte page, unsigned short *sum, PadByte bank);

/* Free the pages of a file that lie in one bank. The last link read goes
 * to `last`, so the caller can continue in the bank it names. */
int __osPfsReleasePages(PadDevice *device, PageLinks *links, PadByte first,
                      unsigned short *sum, PadByte bank, PageLink *last, int release_first)
{
    PageLink next, previous;
    int result, lowest;

    next = links->page[first];
    lowest = next.value != PAGE_LAST ? FIRST_DATA_PAGE(device, next.at.bank)
                                     : FIRST_DATA_PAGE(device, bank);
    if (next.at.page < lowest && next.value != PAGE_LAST)
        return PAK_CORRUPT;
    *last = next;
    if (release_first == 1)
        links->page[first].value = PAGE_FREE;
    result = __osBlockSum(device, first, sum, bank);
    if (result)
        return result;
    if (next.value == PAGE_LAST)
        return 0;
    if (next.value >= device->firstPage) {
        do {
            previous = next;
            next = links->page[previous.at.page];
            links->page[previous.at.page].value = PAGE_FREE;
            result = __osBlockSum(device, previous.at.page, sum, bank);
            if (result)
                return result;
        } while (next.at.bank == bank && next.value >= device->firstPage);
        if (next.value >= device->firstPage)
            links->page[next.at.page].value = PAGE_FREE;
    }
    *last = next;
    return 0;
}
