#include "audio_read.h"
extern void wess_apply_note_on(int, int, byte, byte);

void wess_receive_note_on(void)
{
    int handle;
    int index;
    byte key;
    byte velocity;

    wess_read_payload(&handle, 4);
    wess_read_payload(&index, 4);
    wess_read_payload(&key, 1);
    wess_read_payload(&velocity, 1);
    wess_apply_note_on(handle, index, key, velocity);
}
