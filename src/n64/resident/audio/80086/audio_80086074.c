#include "audio_resume.h"

void wess_begin_note_capture(int mask)
{
    field_800A81FC = &field_800BCAF0;
    if (field_800A81FC) {
        field_800A81FC->count = 0;
        field_800A81FC->mask = mask;
    }
}
