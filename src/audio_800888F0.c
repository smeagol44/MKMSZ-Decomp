#include "audio_module.h"

int func_800888F0(int index)
{
    int cleared = 0;

    if (field_800BCE20) {
        if (!func_80087FFC(index)) return 0;
        if (MODULE_ENTRY(index)->tracks) {
            MODULE_ENTRY(index)->tracks = 0;
            cleared = 1;
        }
    }
    return cleared;
}
