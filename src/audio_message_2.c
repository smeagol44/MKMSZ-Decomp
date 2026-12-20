#include "audio_message.h"

void wess_queue_sfx_level(signed char value)
{
    wess_enter_critical();
    wess_append_opcode(WESS_MSG_SFX_LEVEL);
    wess_append_payload(&value, 1);
    wess_leave_critical();
}
