/* Private demonstration: render WESS events from a locally supplied image.
 *
 *   wess_render --rom IMAGE --list
 *   wess_render --rom IMAGE --verify
 *   wess_render --rom IMAGE --event 1 [--event 7 ...] [--seconds 8] --wav out.wav
 *   wess_render --rom IMAGE --event 1 --trace [--ticks 600]
 *   wess_render --rom IMAGE --sfx 12 --pan 40 --wav hit.wav  (gameplay sound descriptor)
 *   wess_render --rom IMAGE --event 1 --play          (SDL3 builds only)
 *   wess_render --rom IMAGE --script FILE             (requests over time, for the stock oracle)
 *
 * Only the clean USA Rev. 0 big-endian image is accepted, checked by its
 * SHA-256. The image is opened read-only and a WAV file is never written
 * over an existing file. Output files are for the owner's machine only.
 * --trace prints the synthesizer calls in the format of the stock oracle
 * (tools/traces/audio/trace_native_audio.py). */
#include "cartridge.h"
#include "sound.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef WESS_WITH_SDL
#include <SDL3/SDL.h>
#endif

typedef struct { WessSynth *synth; int trace; } Sink;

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

/* One request per line, as trace_native_audio.py --scripts writes them. */
static int run_script(WessSequencer *seq, const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[128], name[16];
    while (fgets(line, sizeof line, f)) {
        int a = 0, b = 0, level = 0, pan = 0, bend = 0;
        if (sscanf(line, "%15s %d %d %d %d %d", name, &a, &b, &level, &pan, &bend) < 1) continue;
        WessTrackParams p = {0};
        p.level = (uint8_t)a;
        if (!strcmp(name, "tick")) while (a--) wess_tick(seq);
        else if (!strcmp(name, "play")) wess_play(seq, a, b);
        else if (!strcmp(name, "stop")) wess_request(seq, WESS_STOP_EVENT, a, NULL);
        else if (!strcmp(name, "stoptag")) wess_request(seq, WESS_STOP_TAG, a, NULL);
        else if (!strcmp(name, "stopall")) wess_request(seq, WESS_STOP_ALL, 0, NULL);
        else if (!strcmp(name, "pause")) wess_request(seq, WESS_PAUSE_EVENT, a, NULL);
        else if (!strcmp(name, "resume")) wess_request(seq, WESS_RESUME_EVENT, a, NULL);
        else if (!strcmp(name, "pauseall")) wess_request(seq, WESS_PAUSE_ALL, 0, NULL);
        else if (!strcmp(name, "resumeall")) wess_request(seq, WESS_RESUME_ALL, 0, NULL);
        else if (!strcmp(name, "effects")) wess_request(seq, WESS_EFFECT_LEVEL, 0, &p);
        else if (!strcmp(name, "music")) wess_request(seq, WESS_MUSIC_LEVEL, 0, &p);
        else if (!strcmp(name, "stereo")) seq->stereo = a != 0;
        else if (!strcmp(name, "update")) {
            p.flags = (unsigned)b;
            p.level = (uint8_t)level;
            p.pan = (uint8_t)pan;
            p.pitch_bend = (int16_t)bend;
            wess_request(seq, WESS_UPDATE_TAG, a, &p);
        } else if (!strcmp(name, "status")) printf("event %d %d\n", a, wess_event_status(seq, a));
        else if (!strcmp(name, "tagged")) printf("tag %d %d\n", a, wess_tag_status(seq, a));
        else { fclose(f); return 0; }
    }
    fclose(f);
    return !seq->lost;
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
    const char *rom = NULL, *wav = NULL, *script = NULL;
    int events[16], sfx[16], event_count = 0, sfx_count = 0, pan = 64, list = 0, check = 0, trace = 0, play = 0;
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
        else if (!strcmp(argv[i], "--script") && i + 1 < argc) script = argv[++i];
        else if (!strcmp(argv[i], "--list")) list = 1;
        else if (!strcmp(argv[i], "--verify")) check = 1;
        else if (!strcmp(argv[i], "--trace")) trace = 1;
        else if (!strcmp(argv[i], "--play")) play = 1;
        else { fprintf(stderr, "unknown argument %s\n", argv[i]); return 2; }
    }
    if (!rom) { fprintf(stderr, "usage: wess_render --rom IMAGE [--list|--verify|--event N ...]\n"); return 2; }
    if (wav && !wess_output_available(wav)) {
        fprintf(stderr, "%s already exists; choose a new output file\n", wav);
        return 1;
    }
    size_t size;
    uint8_t *image = read_file(rom, &size);
    if (!image) { fprintf(stderr, "cannot read %s\n", rom); return 1; }
    if (!cartridge_authentic(image, size)) {
        fprintf(stderr, "%s is not the clean USA Rev. 0 big-endian image\n", rom);
        return 1;
    }
    WessBank bank;
    char error[128];
    if (!wess_bank_load(&bank, image, size, &mkmsz_sounds, error, sizeof error)) { fprintf(stderr, "bank: %s\n", error); return 1; }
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
    if (script) {
        Sink s = {NULL, 1};
        WessSequencer seq;
        wess_sequencer_init(&seq, &bank, sink, &s);
        if (!run_script(&seq, script)) { fprintf(stderr, "cannot run %s\n", script); status = 1; }
    }
    if (event_count || sfx_count) {
        WessSynth synth;
        WessSequencer seq;
        Sink s = {NULL, trace};
        if (wav || play) {
            if (!wess_synth_init(&synth, &bank, WESS_OUTPUT_RATE) || !wess_synth_prepare(&synth)) return 1;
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
            if (!wess_write_wav(wav, pcm, frames, WESS_OUTPUT_RATE)) { fprintf(stderr, "cannot write %s\n", wav); status = 1; }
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
