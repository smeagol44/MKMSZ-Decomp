/* Private demonstration: render WESS events from a locally supplied image.
 *
 *   wess_render --rom IMAGE --list
 *   wess_render --rom IMAGE --verify
 *   wess_render --rom IMAGE --event 1 [--event 7 ...] [--seconds 8] --wav out.wav
 *   wess_render --rom IMAGE --event 1 --trace [--ticks 600]
 *   wess_render --rom IMAGE --sfx 12 --pan 40 --wav hit.wav  (gameplay sound descriptor)
 *   wess_render --rom IMAGE --event 1 --play          (SDL3 builds only)
 *
 * The image is read-only. Output files are for the owner's machine only.
 * --trace prints the synthesizer calls in the format of the stock oracle
 * (tools/traces/audio/trace_native_audio.py). */
#include "wess.h"
#include "../rules/sha256.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef WESS_WITH_SDL
#include <SDL3/SDL.h>
#endif

typedef struct { WessSynth *synth; int trace; } Sink;

static void sha256_hex(const uint8_t *data, size_t size, char hex[65])
{
    Sha sha;
    uint8_t out[32];
    sha_init(&sha);
    sha_add(&sha, data, (uint32_t)size);
    sha_end(&sha, out);
    for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", out[i]);
}

static void sink(void *context, unsigned tick, const WessOp *op)
{
    Sink *s = context;
    if (s->synth) wess_synth_apply(s->synth, op);
    if (!s->trace) return;
    uint32_t bits;
    memcpy(&bits, &op->rate, 4);
    switch (op->kind) {
    case WESS_OP_ALLOCATE: printf("%u alloc %d %d\n", tick, op->voice, op->value); break;
    case WESS_OP_START: printf("%u start %d %d %08X %d %d %d %d\n", tick, op->voice, op->wave, (unsigned)bits,
                               op->level, op->pan, op->control15, op->usec); break;
    case WESS_OP_RATE: printf("%u rate %d %08X\n", tick, op->voice, (unsigned)bits); break;
    case WESS_OP_RAMP: printf("%u ramp %d %d %d\n", tick, op->voice, op->level, op->usec); break;
    case WESS_OP_STOP: printf("%u stop %d\n", tick, op->voice); break;
    case WESS_OP_RELEASE: printf("%u release %d\n", tick, op->voice); break;
    case WESS_OP_PRIORITY: printf("%u prio %d %d\n", tick, op->voice, op->value); break;
    case WESS_OP_CONTROL: printf("%u ctl %d %d\n", tick, op->voice, op->value); break;
    }
}

static uint8_t *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *data = n > 0 ? malloc((size_t)n) : NULL;
    if (data && fread(data, 1, (size_t)n, f) != (size_t)n) { free(data); data = NULL; }
    fclose(f);
    *size = data ? (size_t)n : 0;
    return data;
}

static void put16(FILE *f, unsigned v) { fputc((int)(v & 255), f); fputc((int)(v >> 8 & 255), f); }
static void put32(FILE *f, uint32_t v) { put16(f, v & 0xFFFF); put16(f, v >> 16); }

static int write_wav(const char *path, const int16_t *pcm, size_t frames, int rate)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    uint32_t bytes = (uint32_t)(frames * 4);
    fwrite("RIFF", 1, 4, f); put32(f, 36 + bytes); fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16); put16(f, 1); put16(f, 2); put32(f, (uint32_t)rate); put32(f, (uint32_t)rate * 4);
    put16(f, 4); put16(f, 16); fwrite("data", 1, 4, f); put32(f, bytes);
    for (size_t i = 0; i < frames * 2; i++) put16(f, (uint16_t)pcm[i]);
    return fclose(f) == 0;
}

static int verify(const WessBank *bank)
{
    long samples = 0;
    int loops = 0, bad = 0, clipped = 0;
    for (int i = 0; i < bank->wave_count; i++) {
        int16_t *pcm;
        int n = wess_decode_wave(bank, i, &pcm);
        if (n < 0) { printf("wave %d failed\n", i); bad++; continue; }
        samples += n;
        for (int j = 0; j < n; j++) clipped += pcm[j] == 32767 || pcm[j] == -32768;
        const WessWave *w = &bank->waves[i];
        if (w->loop >= 0) {
            const WessLoop *l = &bank->loops[w->loop];
            int end = (int)(l->start & ~15u) + 16;
            if (end > n || memcmp(pcm + end - 16, l->state, sizeof l->state)) { printf("wave %d loop state differs\n", i); bad++; }
            else loops++;
        }
        free(pcm);
    }
    int tracks = 0, music = 0;
    for (int e = 0; e < bank->event_count; e++) {
        tracks += bank->events[e].track_count;
        music += bank->events[e].track_count && bank->events[e].tracks[0].kind == 1;
    }
    printf("patches %d subpatches %d waves %d loops %d books %d events %d (%d music) tracks %d\n",
           bank->patch_count, bank->subpatch_count, bank->wave_count, bank->loop_count, bank->book_count,
           bank->event_count, music, tracks);
    printf("decoded %ld samples (%.1f s at 22050 Hz), %d clipped, %d/%d loop states match, %d failures\n",
           samples, samples / 22050.0, clipped, loops, bank->loop_count, bad);
    return bad == 0;
}

int main(int argc, char **argv)
{
    const char *rom = NULL, *wav = NULL;
    int events[16], sfx[16], event_count = 0, sfx_count = 0, pan = 64, list = 0, check = 0, trace = 0, play = 0, any = 0;
    double seconds = 0;
    int ticks = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--rom") && i + 1 < argc) rom = argv[++i];
        else if (!strcmp(argv[i], "--wav") && i + 1 < argc) wav = argv[++i];
        else if (!strcmp(argv[i], "--event") && i + 1 < argc && event_count < 16) events[event_count++] = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--sfx") && i + 1 < argc && sfx_count < 16) sfx[sfx_count++] = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--pan") && i + 1 < argc) pan = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--seconds") && i + 1 < argc) seconds = atof(argv[++i]);
        else if (!strcmp(argv[i], "--ticks") && i + 1 < argc) ticks = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--list")) list = 1;
        else if (!strcmp(argv[i], "--verify")) check = 1;
        else if (!strcmp(argv[i], "--trace")) trace = 1;
        else if (!strcmp(argv[i], "--play")) play = 1;
        else if (!strcmp(argv[i], "--any-image")) any = 1;
        else { fprintf(stderr, "unknown argument %s\n", argv[i]); return 2; }
    }
    if (!rom) { fprintf(stderr, "usage: wess_render --rom IMAGE [--list|--verify|--event N ...]\n"); return 2; }
    size_t size;
    uint8_t *image = read_file(rom, &size);
    if (!image) { fprintf(stderr, "cannot read %s\n", rom); return 1; }
    char digest[65];
    sha256_hex(image, size, digest);
    if (strcmp(digest, wess_stock_sha256) && !any) {
        fprintf(stderr, "image SHA-256 %s is not the clean USA Rev. 0 big-endian image\n", digest);
        return 1;
    }
    WessBank bank;
    char error[128];
    if (!wess_bank_load(&bank, image, size, error, sizeof error)) { fprintf(stderr, "bank: %s\n", error); return 1; }
    int status = 0;
    if (list) {
        for (int e = 0; e < bank.event_count; e++) {
            const WessEvent *ev = &bank.events[e];
            if (!ev->track_count) continue;
            printf("%d %s tracks %d tempo %d ppq %d\n", e, ev->tracks[0].kind ? "music" : "sfx",
                   ev->track_count, ev->tracks[0].tempo, ev->tracks[0].pulses_per_beat);
        }
    }
    if (check) status |= !verify(&bank);
    if (event_count || sfx_count) {
        WessSynth synth;
        WessSequencer seq;
        Sink s = {NULL, trace};
        if (wav || play) {
            if (!wess_synth_init(&synth, &bank, WESS_OUTPUT_RATE)) return 1;
            s.synth = &synth;
        }
        wess_sequencer_init(&seq, &bank, sink, &s);
        for (int i = 0; i < event_count; i++)
            if (!wess_play(&seq, events[i], 0)) fprintf(stderr, "event %d did not start\n", events[i]);
        for (int i = 0; i < sfx_count; i++)
            if (!wess_play_sfx(&seq, sfx[i], 0, pan, 0, 0)) fprintf(stderr, "sound %d did not start\n", sfx[i]);
        int tick_samples = wess_samples_for_usec(WESS_OUTPUT_RATE, WESS_TICK_USEC);
        int limit = ticks ? ticks : seconds > 0 ? (int)(seconds * WESS_OUTPUT_RATE / tick_samples) : 120 * 60;
        size_t capacity = (size_t)limit * (size_t)tick_samples * 2;
        int16_t *pcm = s.synth ? calloc(capacity, sizeof *pcm) : NULL;
        float *block = calloc((size_t)tick_samples * 2, sizeof *block);
        size_t frames = 0;
        for (int t = 0; t < limit; t++) {
            if (!ticks && seconds <= 0 && !wess_busy(&seq)) break;
            wess_tick(&seq);
            if (!pcm) continue;
            memset(block, 0, sizeof *block * (size_t)tick_samples * 2);
            wess_synth_render(&synth, block, tick_samples);
            for (int j = 0; j < tick_samples * 2; j++) {
                float x = block[j];
                pcm[frames * 2 + (size_t)j] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x);
            }
            frames += (size_t)tick_samples;
        }
        if (wav && pcm) {
            if (!write_wav(wav, pcm, frames, WESS_OUTPUT_RATE)) { fprintf(stderr, "cannot write %s\n", wav); status = 1; }
            else fprintf(stderr, "wrote %.2f s to %s\n", (double)frames / WESS_OUTPUT_RATE, wav);
        }
        if (play && pcm) {
#ifdef WESS_WITH_SDL
            SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, WESS_OUTPUT_RATE};
            if (!SDL_Init(SDL_INIT_AUDIO)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); status = 1; }
            else {
                SDL_AudioStream *stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
                if (!stream) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); status = 1; }
                else {
                    SDL_PutAudioStreamData(stream, pcm, (int)(frames * 4));
                    SDL_FlushAudioStream(stream);
                    SDL_ResumeAudioStreamDevice(stream);
                    while (SDL_GetAudioStreamQueued(stream) > 0) SDL_Delay(20);
                    SDL_Delay(100);
                    SDL_DestroyAudioStream(stream);
                }
                SDL_Quit();
            }
#else
            fprintf(stderr, "this build has no SDL3 playback; use --wav\n");
            status = 1;
#endif
        }
        free(block);
        free(pcm);
        if (s.synth) wess_synth_free(&synth);
    }
    wess_bank_free(&bank);
    free(image);
    return status;
}
