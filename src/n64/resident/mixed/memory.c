#include "audio_synth.h"

typedef unsigned char byte;
typedef unsigned int u32;

void audio_unlink_node(void *address)
{
    if (((PairLink *)address)->next) ((PairLink *)address)->next->prev = ((PairLink *)address)->prev;
    if (((PairLink *)address)->prev) ((PairLink *)address)->prev->next = ((PairLink *)address)->next;
}

void audio_arena_init(void *storage, u32 address, u32 length)
{
    Arena *arena = storage;
    int pad = 16 - (address & 15);
    if (pad != 16) arena->start = address + pad;
    else arena->start = address;
    arena->length = length;
    arena->fieldC = 0;
    arena->cursor = arena->start;
}

SynthUpdate *synth_take_update(void)
{
    Synth *list = field_800A8210;
    SynthUpdate *head = list->freeUpdates, *result = 0;
    if (head) {
        result = head;
        list->freeUpdates = result->next;
        result->next = 0;
    }
    return result;
}

void synth_return_update(SynthUpdate *entry)
{
    Synth *list = field_800A8210;
    entry->next = list->freeUpdates;
    list->freeUpdates = entry;
}

int string_byte_length(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return p - s;
}

byte *copy_bytes_forward(byte *dst, const byte *src, u32 count)
{
    byte *out = dst;
    while (count) {
        *out++ = *src++;
        count--;
    }
    return dst;
}

void synth_init_filter(SynthFilter *filter, SynthPull pull, SynthParam param, unsigned type)
{
    filter->input = 0;
    filter->pull = pull;
    filter->param = param;
    filter->fieldC = 0;
    filter->fieldE = 0;
    filter->type = type;
}

int synth_effect_parameter(void *storage, int mode, void *value)
{
    if (mode == SYNTH_SET_INPUT) ((SynthFilter *)storage)->input = value;
    return 0;
}
