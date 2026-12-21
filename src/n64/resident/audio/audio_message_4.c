#include "audio_message.h"
#include "track_params.h"

void wess_queue_track_change(int handle, int index, int value, TrackChange apply)
{
    wess_enter_critical();
    wess_append_opcode(WESS_MSG_TRACK_CHANGE);
    wess_append_payload(&handle, 4);
    wess_append_payload(&index, 4);
    wess_append_payload(&value, 4);
    wess_append_payload(&apply, 4);
    wess_leave_critical();
}
