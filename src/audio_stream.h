#include "audio_message.h"

extern int audio_queue_full;
extern volatile int audio_queue_count;
extern unsigned char audio_queue[];
extern unsigned char audio_payload[0x2000], *audio_read, *audio_write;
extern void (*audio_commands[])(void);
extern void func_800845A0(unsigned char *, unsigned char *, int);
