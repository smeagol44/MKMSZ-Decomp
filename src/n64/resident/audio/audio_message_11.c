#include "audio_message.h"

void wess_queue_tag_update(int value, void *record)
{
    wess_enter_critical();
    wess_append_opcode(WESS_MSG_UPDATE_TAG);
    wess_append_payload(&value, 4);
    wess_append_payload(record, 20);
    wess_leave_critical();
}
