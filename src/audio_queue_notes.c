#include "audio_message.h"
#include "track_params.h"

void wess_queue_patch(int handle, int index, unsigned short value)
{
    wess_queue_track_change(handle, index, value, wess_apply_patch_command);
}

void wess_queue_note_on(int handle, int index, unsigned char key, unsigned char velocity)
{
    wess_enter_critical();
    wess_append_opcode(WESS_MSG_NOTE_ON);
    wess_append_payload(&handle, 4);
    wess_append_payload(&index, 4);
    wess_append_payload(&key, 1);
    wess_append_payload(&velocity, 1);
    wess_leave_critical();
}
