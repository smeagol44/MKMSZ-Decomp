#include "audio_dma.h"
extern unsigned char field_800B3D10[];
extern IoMesg *field_800BA480;

unsigned audio_cache_sample(unsigned address, int length, void *context)
{
    void *data;
    unsigned odd;
    AudioBlock *head;
    unsigned framePadding;
    AudioBlock *block, *prev = 0;

    for (block = field_800BA440.active; block; block = block->next) {
        int start = block->address;
        int end = start + field_800A8000;
        if (address < (unsigned)start) break;
        prev = block;
        if ((int)address + length <= end) {
            block->lastFrame = D_800A7F60;
            return func_8008FAC0(block->data + (address - (unsigned)start));
        }
    }

    block = field_800BA440.free;
    if (!block) {
        audio_report_diagnostic(field_800B3D10, 0, 0);
        /* The fallback converts the list node itself to a physical address. */
        return func_8008FAC0(field_800BA440.active);
    }
    field_800BA440.free = block->next;
    audio_unlink_node(block);
    if (prev) {
        audio_insert_after(block, prev);
    } else if ((head = field_800BA440.active) != 0) {
        field_800BA440.active = block;
        block->next = head;
        block->prev = 0;
        head->prev = block;
    } else {
        field_800BA440.active = block;
        block->next = 0;
        block->prev = 0;
    }

    data = block->data;
    odd = address & 1;
    address -= odd;
    block->address = address;
    block->lastFrame = D_800A7F60;
    func_8008E0E0(&field_800BA480[field_800A7F64++], 1, 0, address, data,
                  field_800A8000, &field_800BA468);
    return func_8008FAC0(data) + odd;
}
