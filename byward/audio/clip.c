/* One sound effect on its own, rendered ahead of time. */
#include <byward/wess.h>
#include <stdlib.h>
#include <string.h>

enum { LONGEST = 4 * WESS_OUTPUT_RATE };

static void synth(void *data, unsigned tick, const WessOp *op)
{
    (void)tick;
    wess_synth_apply(data, op);
}

int16_t *wess_clip(const WessBank *bank, int sfx, size_t *frames)
{
    const int block = wess_samples_for_usec(WESS_OUTPUT_RATE, WESS_TICK_USEC);
    int16_t *clip = malloc((size_t)LONGEST * 2 * sizeof *clip);
    float *mixed = malloc((size_t)block * 2 * sizeof *mixed);
    WessSequencer *seq = malloc(sizeof *seq);
    WessSynth *voices = calloc(1, sizeof *voices);
    int good = 0;
    *frames = 0;
    if (clip && mixed && seq && voices && wess_synth_init(voices, bank, WESS_OUTPUT_RATE)) {
        wess_sequencer_init(seq, bank, synth, voices);
        good = wess_play_sfx(seq, sfx, 0, 64, 0, 0);
        while (good && wess_busy(seq) && *frames + (size_t)block <= LONGEST) {
            memset(mixed, 0, (size_t)block * 2 * sizeof *mixed);
            wess_tick(seq);
            wess_synth_render(voices, mixed, block);
            for (int i = 0; i < block * 2; ++i) {
                const float x = mixed[i];
                clip[*frames * 2 + (size_t)i] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
            }
            *frames += (size_t)block;
        }
        wess_synth_free(voices);
    }
    free(voices);
    free(seq);
    free(mixed);
    if (good && *frames) return clip;
    free(clip);
    return NULL;
}
