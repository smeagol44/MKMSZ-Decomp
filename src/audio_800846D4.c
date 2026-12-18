#include "audio_stream.h"

void func_800846D4(void *destination, int bytes)
{
    func_800845A0(destination, audio_read, bytes);
    audio_read += bytes;
}
