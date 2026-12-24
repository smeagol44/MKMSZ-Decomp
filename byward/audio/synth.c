/* Host replacement for the stock software synthesizer and RSP audio task.
 * The parameter handling follows the matched voice filter (alEnvmixerPull,
 * 80090FD0, and _pullSubFrame, 800915F0) and rate filter (alResamplePull,
 * 80091E90): squared levels, the resident equal-power pan table, ramps that
 * multiply every eight samples, a rate quantized to 1/32768 and limited to
 * 1.99996, and updates applied at the sample of the player callback. The
 * RSP's own resampling filter and envelope rounding are not reproduced:
 * four-point cubic interpolation and floating point gains stand in. */
#include <byward/wess.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

int wess_synth_init(WessSynth *synth, const WessBank *bank, int output_rate)
{
    memset(synth, 0, sizeof *synth);
    synth->bank = bank;
    synth->output_rate = output_rate;
    synth->tick_samples = wess_samples_for_usec(output_rate, WESS_TICK_USEC);
    synth->effect_gain = synth->music_gain = 1;
    synth->pcm = calloc((size_t)bank->wave_count, sizeof *synth->pcm);
    synth->pcm_length = calloc((size_t)bank->wave_count, sizeof *synth->pcm_length);
    return synth->pcm && synth->pcm_length;
}

void wess_synth_free(WessSynth *synth)
{
    if (synth->pcm)
        for (int i = 0; i < synth->bank->wave_count; i++) free(synth->pcm[i]);
    free(synth->pcm);
    free(synth->pcm_length);
    memset(synth, 0, sizeof *synth);
}

static const int16_t *wave_pcm(WessSynth *synth, int wave, int *length)
{
    if (!synth->pcm[wave]) synth->pcm_length[wave] = wess_decode_wave(synth->bank, wave, &synth->pcm[wave]);
    *length = synth->pcm_length[wave] < 0 ? 0 : synth->pcm_length[wave];
    return synth->pcm[wave];
}

int wess_synth_prepare(WessSynth *synth)
{
    int ok = 1, length;
    for (int i = 0; i < synth->bank->wave_count; i++) ok &= wave_pcm(synth, i, &length) != NULL;
    return ok;
}

static int targets(const WessSynth *synth, const WessSynthVoice *v, int b)
{
    return v->level * synth->bank->pan_gain[b ? 127 - v->pan : v->pan] >> 15;
}

/* The update branch shared by ramps and control bytes in alEnvmixerPull. */
static void settle_levels(const WessSynth *synth, WessSynthVoice *v)
{
    if (v->elapsed >= v->duration) {
        v->targetA = targets(synth, v, 0);
        v->targetB = targets(synth, v, 1);
        v->elapsed = v->duration;
        v->levelA = (float)v->targetA;
        v->levelB = (float)v->targetB;
    } else {
        v->levelA = (float)(int16_t)wess_ramp_level(v->levelA, v->elapsed, v->wholeA, (uint16_t)v->fractionA);
        v->levelB = (float)(int16_t)wess_ramp_level(v->levelB, v->elapsed, v->wholeB, (uint16_t)v->fractionB);
    }
    if (v->levelA == 0) v->levelA = 1;
    if (v->levelB == 0) v->levelB = 1;
}

void wess_synth_apply(WessSynth *synth, const WessOp *op)
{
    if (op->voice < 0 || op->voice >= WESS_VOICES) return;
    WessSynthVoice *v = &synth->voices[op->voice];
    switch (op->kind) {
    case WESS_OP_START: {
        int length;
        const int16_t *pcm = wave_pcm(synth, op->wave, &length);
        const WessWave *w = &synth->bank->waves[op->wave];
        memset(v, 0, sizeof *v);
        v->active = pcm != NULL;
        v->wave = op->wave;
        v->music = op->kind_of_track == WESS_MUSIC;
        v->pcm = pcm;
        v->length = length;
        v->loop_start = v->loop_end = 0;
        if (w->loop >= 0) {
            const WessLoop *l = &synth->bank->loops[w->loop];
            if (l->count && l->end > l->start && (int)l->end <= length) {
                v->loop_start = (int)l->start;
                v->loop_end = (int)l->end;
                v->loop_count = l->count;
            }
        }
        v->rate = op->rate;
        v->resetMix = 1;
        v->elapsed = 0;
        v->duration = wess_aligned_samples_for_usec(synth->output_rate, op->usec);
        v->level = ((int16_t)op->level * (int16_t)op->level) >> 15;
        v->pan = op->pan & 127;
        v->mixA = synth->bank->pan_gain[op->control15 & 127];
        v->mixB = synth->bank->pan_gain[127 - (op->control15 & 127)];
        if (v->duration) {
            v->levelA = v->levelB = 1;
        } else {
            v->levelA = (float)targets(synth, v, 0);
            v->levelB = (float)targets(synth, v, 1);
        }
        break;
    }
    case WESS_OP_RATE:
        v->rate = op->rate;
        break;
    case WESS_OP_RAMP:
    case WESS_OP_CONTROL:
        if (!v->active) break;
        settle_levels(synth, v);
        if (op->kind == WESS_OP_CONTROL) {
            v->pan = op->value & 127;
        } else {
            v->elapsed = 0;
            v->level = ((int16_t)op->level * (int16_t)op->level) >> 15;
            v->duration = wess_aligned_samples_for_usec(synth->output_rate, op->usec);
        }
        v->resetMix = 1;
        break;
    case WESS_OP_STOP:
        v->active = 0;
        break;
    default: /* allocation, priority and unit release are inaudible */
        break;
    }
}

static float source_sample(const WessSynthVoice *v, int64_t i)
{
    if (i < 0) return 0;
    if (v->loop_end && i >= v->loop_end) {
        int64_t span = v->loop_end - v->loop_start, k = (i - v->loop_start) / span;
        if (v->loop_count == 0xFFFFFFFFu || k <= (int64_t)v->loop_count)
            i = v->loop_start + (i - v->loop_start) % span;
        else
            i -= (int64_t)v->loop_count * span;
    }
    return i < v->length ? v->pcm[i] : 0.0f;
}

static float ramp_gain(float level, int target, double factor, int groups)
{
    double g = level * pow(factor, groups);
    if (factor >= 1.0 ? g > target : g < target) g = target;
    return (float)g;
}

void wess_synth_render(WessSynth *synth, float *out, int frames)
{
    for (int n = 0; n < WESS_VOICES; n++) {
        WessSynthVoice *v = &synth->voices[n];
        if (!v->active || !frames) continue;
        if (v->resetMix) {
            uint16_t fraction;
            v->resetMix = 0;
            v->targetA = targets(synth, v, 0);
            v->wholeA = wess_ramp_rate(v->levelA, v->targetA, v->duration, &fraction);
            v->fractionA = fraction;
            v->targetB = targets(synth, v, 1);
            v->wholeB = wess_ramp_rate(v->levelB, v->targetB, v->duration, &fraction);
            v->fractionB = fraction;
            v->ramp_samples = 0;
        }
        /* Rate filter: quantize, then step a 1/32768 phase per output frame. */
        float rate = v->rate > 1.99996f ? 1.99996f : v->rate;
        uint32_t pitch = (uint32_t)(int)(rate * 32768.0f);
        double factorA = ((int)((unsigned)v->wholeA << 16) + (double)(uint16_t)v->fractionA) / 65536.0;
        double factorB = ((int)((unsigned)v->wholeB << 16) + (double)(uint16_t)v->fractionB) / 65536.0;
        float dry = v->mixA / 32768.0f * (v->music ? synth->music_gain : synth->effect_gain); /* no auxiliary effect: the wet send is discarded */
        for (int f = 0; f < frames; f++) {
            int groups = ((v->ramp_samples + f) >> 3) + 1;
            float gainA = ramp_gain(v->levelA, v->targetA, factorA, groups) / 32768.0f;
            float gainB = ramp_gain(v->levelB, v->targetB, factorB, groups) / 32768.0f;
            float t = (float)v->phase / 32768.0f;
            float p0 = source_sample(v, v->position - 2), p1 = source_sample(v, v->position - 1);
            float p2 = source_sample(v, v->position), p3 = source_sample(v, v->position + 1);
            float s = p1 + 0.5f * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0)));
            out[2 * f] += s * gainA * dry;
            out[2 * f + 1] += s * gainB * dry;
            v->phase += pitch;
            v->position += (int64_t)(v->phase >> 15);
            v->phase &= 0x7FFF;
        }
        v->elapsed += frames;
        v->ramp_samples += frames;
        if (v->elapsed > v->duration) v->elapsed = v->duration;
    }
}
