/* Echo I: does miniaudio's engine start sounds on the exact frame requested?
 *
 * Offline: the engine runs with noDevice and is pulled in fixed 480-frame
 * blocks, like a device callback. Each test sound is a single impulse, so its
 * first non-zero output frame is its start. Results are "offline library
 * output", not device measurements. Original test code; miniaudio itself is
 * not shipped (see README).
 *
 * usage: echo_miniaudio > miniaudio_result.txt
 */
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_DEVICE_IO
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#include "miniaudio.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define RATE 48000
#define BLOCK 480
#define N 48

static float impulse[N][64];
static ma_audio_buffer buf[N];
static ma_sound snd[N];
static ma_uint64 want[N];

int main(void)
{
    ma_engine_config ec = ma_engine_config_init();
    ec.noDevice = MA_TRUE;
    ec.channels = 1;
    ec.sampleRate = RATE;
    ma_engine engine;
    if (ma_engine_init(&ec, &engine) != MA_SUCCESS) { printf("engine init failed\n"); return 1; }

    /* 40 sounds on a 30 Hz grid with sub-block offsets, 3 on the same frame,
     * 1 scheduled in the past, 4 with pitch != 1 (resampled). */
    for (int i = 0; i < N; i++) {
        impulse[i][0] = 1.0f;
        float pitch = 1.0f;
        if (i < 40) want[i] = 2000 + (ma_uint64)i * 1600 + (ma_uint64)((i * 37) % BLOCK);
        else if (i < 43) want[i] = 70000;                /* same frame, overlapping */
        else if (i == 43) want[i] = 0;                   /* already in the past at schedule time */
        else { want[i] = 80000 + (ma_uint64)(i - 44) * 1111; pitch = 1.5f; }
        ma_audio_buffer_config bc = ma_audio_buffer_config_init(ma_format_f32, 1, 64, impulse[i], NULL);
        bc.sampleRate = (i >= 44) ? 22050 : RATE;        /* rate conversion + pitch for 44..47 */
        ma_audio_buffer_init(&bc, &buf[i]);
        ma_uint32 flags = MA_SOUND_FLAG_NO_SPATIALIZATION;
        if (getenv("ECHO_MA_NO_PITCH") && i < 44) flags |= MA_SOUND_FLAG_NO_PITCH;
        ma_sound_init_from_data_source(&engine, &buf[i], flags, NULL, &snd[i]);
        if (i >= 44) ma_sound_set_pitch(&snd[i], pitch);
    }
    /* advance the engine clock by a few blocks before scheduling, so "past" is real */
    static float out[BLOCK];
    for (int b = 0; b < 4; b++) ma_engine_read_pcm_frames(&engine, out, BLOCK, NULL);
    ma_uint64 now = ma_engine_get_time_in_pcm_frames(&engine);
    for (int i = 0; i < N; i++) {
        if (i == 43) want[i] = now - 500;
        ma_sound_set_start_time_in_pcm_frames(&snd[i], want[i]);
        ma_sound_start(&snd[i]);
    }

    /* pull audio and record onsets */
    ma_uint64 onsets[256]; float vals[256]; int nons = 0;
    for (ma_uint64 t = now; t < 100000; t += BLOCK) {
        ma_engine_read_pcm_frames(&engine, out, BLOCK, NULL);
        for (int k = 0; k < BLOCK; k++)
            if (fabsf(out[k]) > 1e-6f && nons < 256) {
                /* an impulse through a resampler smears over a few frames: keep the first */
                if (nons == 0 || t + k > onsets[nons - 1] + 8) { onsets[nons] = t + k; vals[nons] = out[k]; nons++; }
            }
    }

    printf("miniaudio %d.%d.%d, offline engine (noDevice), %d Hz, %d-frame blocks\n",
           MA_VERSION_MAJOR, MA_VERSION_MINOR, MA_VERSION_REVISION, RATE, BLOCK);
    printf("MA_SOUND_FLAG_NO_PITCH on unpitched sounds: %s\n", getenv("ECHO_MA_NO_PITCH") ? "yes" : "no");
    printf("engine time when scheduling: %llu\n", (unsigned long long)now);
    int exact = 0, off = 0;
    printf("id,requested,observed,error_frames,value\n");
    for (int i = 0; i < N; i++) {
        /* match the nearest onset at or after the request (or after `now` for the past one) */
        ma_uint64 base = (i == 43) ? now : want[i];
        int best = -1;
        for (int j = 0; j < nons; j++)
            if (onsets[j] + 2 >= base && (best < 0 || onsets[j] < onsets[best])) best = j;
        long long err = best >= 0 ? (long long)onsets[best] - (long long)want[i] : 999999;
        printf("%d,%llu,%llu,%lld,%.4f\n", i, (unsigned long long)want[i],
               best >= 0 ? (unsigned long long)onsets[best] : 0ULL, err, best >= 0 ? vals[best] : 0.0f);
        if (i < 43) { if (err == 0) exact++; else off++; }
    }
    printf("summary: %d of 43 future starts on the requested frame, %d off; onsets seen %d\n",
           exact, off, nons);
    for (int i = 0; i < N; i++) ma_sound_uninit(&snd[i]);
    ma_engine_uninit(&engine);
    return 0;
}
