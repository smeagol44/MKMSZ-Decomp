/* Debug and critical-section hooks that do nothing in this build. */
#include "action_calls.h"


/* Empty in this revision. The context switch still calls both sites. */
void critical_enter_stub(void) {}

void critical_leave_stub(void) {}

int debug_print_stub(unsigned char *message)
{
    return debug_discard_text(message);
}

void debug_discard_text(byte *arg0)
{

}

void debug_message_stub(char *fmt, ...) {}
