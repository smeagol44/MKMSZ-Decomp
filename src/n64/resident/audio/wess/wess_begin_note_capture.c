#include "audio_resume.h"

void wess_begin_note_capture(int mask)
{
    wess_note_capture = &wess_note_capture_storage;
    if (wess_note_capture) {
        wess_note_capture->count = 0;
        wess_note_capture->mask = mask;
    }
}
