#include "audio_filter.h"
#include "sequence.h"
extern void synth_copy_bytes(unsigned char *, unsigned char *, int);

/* These words are already resolved by wess_initialize_voice_driver. */
#define LOOP ((unsigned *)filter->wave->tuningOrLoop)
#define BOOK ((int *)filter->wave->loopOrBook)

/* SynthParam has an int return slot. No result is supplied here. Both
 * the direct graph setup and the forwarding rate stage discard it. */
int synth_sample_parameter(void *storage, int mode, void *arg)
{
    SampleFilter *filter = storage;
    switch (mode) {
    case 5:
        filter->wave = arg;
        filter->address = filter->wave->address;
        filter->position = 0;
        switch (filter->wave->kind) {
        case 0:
            filter->base.pull = synth_pull_adpcm;
            filter->wave->length = (int)filter->wave->length / 9 * 9;
            filter->bookBytes = BOOK[0] * 2 * BOOK[1] * 8;
            if (LOOP) {
                filter->start = LOOP[0];
                filter->end = LOOP[1];
                filter->loops = LOOP[2];
                synth_copy_bytes((unsigned char *)(LOOP + 3), filter->loopState, 32);
            } else {
                filter->start = filter->end = filter->loops = 0;
            }
            break;
        case 1:
            filter->base.pull = synth_pull_pcm;
            if (LOOP) {
                filter->start = LOOP[0];
                filter->end = LOOP[1];
                filter->loops = LOOP[2];
            } else {
                filter->start = filter->end = filter->loops = 0;
            }
            break;
        }
        break;
    case 4:
        filter->blockOffset = 0;
        filter->decodeFlags = 1;
        filter->position = 0;
        if (filter->wave) {
            filter->address = filter->wave->address;
            switch (filter->wave->kind) {
            case 0:
                /* Keep distinct reset arms for the two loop record sizes. */
                if (LOOP)
                    filter->loops = LOOP[2];
                break;
            case 1:
                if (LOOP)
                    filter->loops = LOOP[2];
                break;
            }
        }
        break;
    }
}
