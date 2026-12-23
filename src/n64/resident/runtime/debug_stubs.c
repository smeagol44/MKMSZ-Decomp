/* Debug and critical-section hooks that do nothing in this build. */
#include "action_calls.h"


/* Empty in this revision. The context switch still calls both sites. */
void critical_enter_stub(void) {}

void critical_leave_stub(void) {}

extern int debug_discard_text(unsigned char *text);

int debug_print_stub(unsigned char *message)
{
    return debug_discard_text(message);
}

void debug_message_stub(char *fmt, ...) {}
