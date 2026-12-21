#include "audio_dma.h"

typedef struct {
    float rate;
    unsigned outputRate;
    int frameSize;
    void *heap;
    void *samples;
    int f14;
    int *f18;
    int f1C;
} AudioConfig;

typedef struct {
    int count0, voiceUnits, updateSlots, padC;
    AudioDma (*createDma)(void *);
    void *heap;
    int outputRate;
    unsigned char mode;
    int *params;
} SynthConfig;
extern void audio_allocate_buffers(SynthConfig *, AudioConfig *);
