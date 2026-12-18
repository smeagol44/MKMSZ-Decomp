#include "audio_dma.h"
extern unsigned char field_800B3D1C[];
extern int field_800A8008;

void func_8007D860(void)
{
    unsigned i;
    void *message;
    AudioBlock *block, *next;

    for (i = 0; i < field_800A7F64; i++) {
        if (osRecvMesg(&field_800BA468, &message, 0) == -1) {
            func_80083B7C(field_800B3D1C, 0, 0);
        }
    }
    for (block = field_800BA440.active; block; block = next) {
        next = block->next;
        if (block->lastFrame + field_800A8008 < D_800A7F60) {
            if (block == field_800BA440.active) field_800BA440.active = block->next;
            func_80088D7C(block);
            if (field_800BA440.free) {
                func_80088D5C(block, field_800BA440.free);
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
