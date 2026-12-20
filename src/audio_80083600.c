extern void wess_free_stub(int value);
#include "audio_edit.h"

void wess_release_edit_space(void)
{
    if (field_800A7FC0 != 0) {
        if (field_800A7FC4 != 0) {
            wess_free_stub(field_800A7FC4);
            field_800A7FC4 = 0;
        }
        field_800A7FC0 = 0;
    }
}
