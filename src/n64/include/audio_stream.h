#include "audio_message.h"

#define AUDIO_QUEUE_CAPACITY 512
#define AUDIO_PAYLOAD_BYTES 0x2000

extern int audio_queue_full;
extern volatile int audio_queue_count;
extern unsigned char audio_queue[];
extern unsigned char audio_payload[AUDIO_PAYLOAD_BYTES], *audio_read, *audio_write;
extern void (*audio_commands[])(void);
extern void wess_copy_payload_bytes(unsigned char *, unsigned char *, int);
