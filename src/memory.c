#include "audio_synth.h"

typedef unsigned char byte;
typedef unsigned int u32;

void func_80088D7C(void *address)
{
    if (((PairLink *)address)->next) ((PairLink *)address)->next->prev = ((PairLink *)address)->prev;
    if (((PairLink *)address)->prev) ((PairLink *)address)->prev->next = ((PairLink *)address)->next;
}

void func_80088DB0(void *storage, u32 address, u32 length)
{
    Arena *arena = storage;
    int pad = 16 - (address & 15);
    if (pad != 16) arena->start = address + pad;
    else arena->start = address;
    arena->length = length;
    arena->fieldC = 0;
    arena->cursor = arena->start;
}

Link *func_800892BC(void)
{
    Synth *list = field_800A8210;
    Link *head = list->head, *result = 0;
    if (head) {
        result = head;
        list->head = result->next;
        result->next = 0;
    }
    return result;
}

void func_800892E8(Link *entry)
{
    Synth *list = field_800A8210;
    entry->next = list->head;
    list->head = entry;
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

void func_80091D00(SynthFilter *filter, SynthPull pull, SynthParam param, unsigned type)
{
    filter->input = 0;
    filter->pull = pull;
    filter->param = param;
    filter->fieldC = 0;
    filter->fieldE = 0;
    filter->type = type;
}

int func_800924F0(u32 *dst, int mode, u32 value)
{
    if (mode == 1) *dst = value;
    return 0;
}
