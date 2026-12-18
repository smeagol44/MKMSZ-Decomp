#include "audio_config.h"
#include "audio_frame.h"

extern void *field_800BA4A0[];
extern int field_800A800C, field_800A8010;
extern void func_8008ECA0(Queue *, void **, int);
extern void func_80086068(int value);
extern void func_80086030(unsigned divisor);
extern int func_8008A3D0(unsigned);
extern int func_8007CCA0(int value, float rate);
extern void func_8007D9E0(void);
extern int func_8007DE84(void);

void func_8007CCEC(AudioConfig *config)
{
    SynthConfig synth;
    int i, pos;
    unsigned framePadding[8];

    func_8008ECA0(&field_800BA488, field_800BA4A0, 8);
    field_800A7F6C = 0;
    field_800A7F70 = 0;
    func_80086068((int)config->samples);
    synth.count0 = field_800A800C;
    synth.count4 = field_800A800C;
    synth.count8 = field_800A8010;
    synth.createDma = func_8007D82C;
    synth.mode = config->f14;
    func_80086030(config->outputRate);
    synth.outputRate = func_8008A3D0(config->outputRate);
    synth.heap = config->heap;
    if (synth.mode == 6) {
        config->f18[1] = func_8007CCA0(config->f18[1], config->outputRate);
        pos = 2;
        for (i = 0; i < config->f18[0]; i++) {
            config->f18[pos] = func_8007CCA0(config->f18[pos], config->outputRate);
            pos++;
            config->f18[pos] = func_8007CCA0(config->f18[pos], config->outputRate);
            pos += 7;
        }
        synth.params = config->f18;
    }
    func_8007CEE0(&synth, config);
    func_8007D9E0();
    func_8007DE84();
    field_800A7F74 = 1;
}
