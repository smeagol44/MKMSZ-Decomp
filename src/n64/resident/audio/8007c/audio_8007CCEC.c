#include "audio_config.h"
#include "audio_frame.h"

extern void *field_800BA4A0[];
extern int wess_voice_limit, field_800A8010;
extern void osCreateMesgQueue(Queue *, void **, int);
extern void wess_set_sample_base(int value);
extern void wess_set_pitch_scale(unsigned divisor);
extern int osAiSetFrequency(unsigned);
extern int audio_delay_samples(int milliseconds, float samplesPerSecond);
extern void audio_install_wess_player(void);
extern int wess_initialize_system(void);

void audio_initialize(AudioConfig *config)
{
    SynthConfig synth;
    int i, pos;
    unsigned framePadding[8];

    osCreateMesgQueue(&field_800BA488, field_800BA4A0, 8);
    field_800A7F6C = 0;
    field_800A7F70 = 0;
    wess_set_sample_base((int)config->samples);
    synth.count0 = wess_voice_limit;
    synth.voiceUnits = wess_voice_limit;
    synth.updateSlots = field_800A8010;
    synth.createDma = audio_create_sample_dma;
    synth.mode = config->f14;
    wess_set_pitch_scale(config->outputRate);
    synth.outputRate = osAiSetFrequency(config->outputRate);
    synth.heap = config->heap;
    if (synth.mode == 6) {
        config->f18[1] = audio_delay_samples(config->f18[1], config->outputRate);
        pos = 2;
        for (i = 0; i < config->f18[0]; i++) {
            config->f18[pos] = audio_delay_samples(config->f18[pos], config->outputRate);
            pos++;
            config->f18[pos] = audio_delay_samples(config->f18[pos], config->outputRate);
            pos += 7;
        }
        synth.params = config->f18;
    }
    audio_allocate_buffers(&synth, config);
    audio_install_wess_player();
    wess_initialize_system();
    field_800A7F74 = 1;
}
