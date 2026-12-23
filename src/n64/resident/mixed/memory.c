#include "audio_synth.h"

typedef unsigned char byte;
typedef unsigned int u32;

void alUnlink(void *address)
{
    if (((PairLink *)address)->next) ((PairLink *)address)->next->prev = ((PairLink *)address)->prev;
    if (((PairLink *)address)->prev) ((PairLink *)address)->prev->next = ((PairLink *)address)->next;
}

void alHeapInit(void *storage, u32 address, u32 length)
{
    Arena *arena = storage;
    int pad = 16 - (address & 15);
    if (pad != 16) arena->start = address + pad;
    else arena->start = address;
    arena->length = length;
    arena->fieldC = 0;
    arena->cursor = arena->start;
}

SynthUpdate *__allocParam(void)
{
    Synth *list = alGlobals;
    SynthUpdate *head = list->freeUpdates, *result = 0;
    if (head) {
        result = head;
        list->freeUpdates = result->next;
        result->next = 0;
    }
    return result;
}

void __freeParam(SynthUpdate *entry)
{
    Synth *list = alGlobals;
    entry->next = list->freeUpdates;
    list->freeUpdates = entry;
}

int libc_strlen(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return p - s;
}

byte *libc_memcpy(byte *dst, const byte *src, u32 count)
{
    byte *out = dst;
    while (count) {
        *out++ = *src++;
        count--;
    }
    return dst;
}

void alFilterNew(SynthFilter *filter, SynthPull pull, SynthParam param, unsigned type)
{
    filter->input = 0;
    filter->pull = pull;
    filter->param = param;
    filter->fieldC = 0;
    filter->fieldE = 0;
    filter->type = type;
}

int alFxParam(void *storage, int mode, void *value)
{
    if (mode == SYNTH_SET_INPUT) ((SynthFilter *)storage)->input = value;
    return 0;
}
