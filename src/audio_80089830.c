#include "audio_synth.h"

void func_80089830(void *storage, SynthVoice *voice, void *data, float rate,
                   unsigned short field10, unsigned char field12, unsigned char field13, int usec)
{
    Synth *synth = storage;
    Link *update;
    SynthFilter *filter;

    if (voice->unit) {
        update = func_800892BC();
        if (update) {
            update->sample = synth->nextSample + voice->unit->delay;
            update->next = 0;
            update->type = 13;
            update->fieldA = voice->field1A;
            update->data.start.field12 = field12;
            update->data.start.field10 = field10;
            update->data.start.field13 = field13;
            update->value.rate = rate;
            update->field14 = func_800893DC(synth, usec);
            update->field18 = data;
            filter = voice->unit->filter;
            filter->param(filter, 3, update);
        }
    }
}
