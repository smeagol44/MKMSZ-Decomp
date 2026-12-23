#include "actors.h"
#include "audio_config.h"
#include "sequence.h"

extern int D_80000300;
extern byte field_802ECCB0[];
extern byte D_80112020[];
extern byte D_00947C80[];
extern byte D_00976D40[];
extern byte D_009B0650[];
extern void audio_diagnostic_callback(byte *, int, int);
extern void audio_arena_init(void *arena, u32 address, u32 length);
extern void audio_set_diagnostic(void (*callback)(byte *, int, int));
extern void audio_read_settings(int *dest);
extern void audio_apply_settings(int *config);
extern void audio_initialize(AudioConfig *config);
extern int wess_measure_bank(void *);
extern int audio_arena_allocate(int, int, void *, int, int);
extern int wess_load_bank(void *, int, int);
extern int wess_measure_event_table(void *, void *);
extern int wess_load_event_table(void *, void *, int, int, int);
extern void wess_stop_all(void);

void audio_start_driver(void)
{
    AudioConfig config;
    int synth[15];
    int size, count, table;

    audio_arena_init(field_802ECCB0, (u32)D_80112020, 0x9C400);
    audio_set_diagnostic(audio_diagnostic_callback);
    audio_read_settings(synth);
    synth[4] = 0x140;
    synth[0] = 0x16B;
    synth[1] += 0x18;
    synth[2] += 0x30;
    synth[7] += 0x18;
    synth[9] += 0xF;
    synth[6] += 8;
    audio_apply_settings(synth);
    if (D_80000300 == 0) config.rate = 50.0f;
    else config.rate = 60.0f;
    config.outputRate = 0x5622;
    config.frameSize = 0x1000;
    config.heap = field_802ECCB0;
    config.samples = D_009B0650;
    config.f14 = 0;
    config.f18 = 0;
    audio_initialize(&config);
    size = wess_measure_bank(D_00947C80);
    wess_load_bank(D_00947C80, audio_arena_allocate(0, 0, field_802ECCB0, 1, size), size);
    count = wess_measure_event_table(wess_state(), D_00976D40);
    table = audio_arena_allocate(0, 0, field_802ECCB0, 1, count);
    wess_load_event_table(wess_state(), D_00976D40, 0, table, count);
    wess_stop_all();
}
