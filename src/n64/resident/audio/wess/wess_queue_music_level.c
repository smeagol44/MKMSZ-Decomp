#include "audio_message.h"

void wess_queue_music_level(signed char value)
{
    wess_enter_critical();
    wess_append_opcode(WESS_MSG_MUSIC_LEVEL);
    wess_append_payload(&value, 1);
    wess_leave_critical();
}
