#include "audio_filter.h"

int func_8009151C(void *storage, int mode, void *arg)
{
    VoiceFilter *filter = storage;
    /* v1 preserves the queue owner for mode 3. Modes 4 and 9 reuse
     * it for the input. These uses never overlap. */
    register VoiceFilter *queue __asm__("$3") = storage;
    register SynthFilter *input __asm__("$3");
    switch (mode) {
    case 1:
        filter->base.input = arg;
        break;
    case 3:
        if (filter->tail)
            filter->tail->next = arg;
        else
            filter->head = arg;
        queue->tail = arg;
        break;
    case 4:
        filter->field38 = 1;
        filter->field48 = 0;
        filter->field1A = 1;
        input = filter->base.input;
        if (input)
            input->param(input, 4, arg);
        break;
    case 9:
        filter->field48 = 1;
        input = filter->base.input;
        if (input)
            input->param(input, 9, arg);
        break;
    default: {
        SynthFilter *source = filter->base.input;
        if (source)
            source->param(source, mode, arg);
        break;
    }
    }
    return 0;
}
