#include "audio_events.h"

/* The common three-byte prefix of commands 20, 21 and 24.
 * Commands 20 and 21 also carry an unaligned low-byte-first label.
 * Byte fields preserve IDO's operand order and static pointer reuse. */
typedef struct {
    unsigned char code, index, value;
} SlotCommand;
