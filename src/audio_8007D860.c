#include "audio_dma.h"
extern unsigned char field_800B3D1C[];
extern int field_800A8008;

void audio_recycle_dma(void)
{
    unsigned i;
    void *message;
    AudioBlock *block, *next;

    for (i = 0; i < field_800A7F64; i++) {
        if (osRecvMesg(&field_800BA468, &message, 0) == -1) {
            audio_report_diagnostic(field_800B3D1C, 0, 0);
        }
    }
    for (block = field_800BA440.active; block; block = next) {
        next = block->next;
        if (block->lastFrame + field_800A8008 < D_800A7F60) {
            if (block == field_800BA440.active) field_800BA440.active = block->next;
            audio_unlink_node(block);
            if (field_800BA440.free) {
                audio_insert_after(block, field_800BA440.free);
            } else {
                field_800BA440.free = block;
                block->next = 0;
                block->prev = 0;
            }
        }
    }
    field_800A7F64 = 0;
    D_800A7F60++;
}
