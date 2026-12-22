/* Echo I: SDL3 harness.
 *
 * Same mixer and game loop, but with real threads, real sleeps and SDL3's
 * audio pipeline. The audio device is whatever SDL opens: on a desktop it is
 * the real sound card; with SDL_AUDIO_DRIVER=disk it is SDL's disk driver,
 * which paces itself with SDL_Delay and writes the final device buffers to
 * SDL_AUDIO_DISK_OUTPUT_FILE. A post-mix callback records (frame, wall time)
 * for every device buffer, and a copy of those buffers is written to
 * <outdir>/out.f32 so the analysis works the same on any driver.
 *
 * usage: echo_sdl <strategy> <fps> <outdir>
 */
#include "echo_game.h"
#include "echo_io.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MARKS 8192

typedef struct {
    EchoMixer *mixer;
    SDL_AudioStream *stream;
    float *tmp; int tmp_frames;
    /* post-mix capture (device thread) */
    FILE *cap;
    SDL_AudioSpec devspec;
    int64_t dev_frames;
    EchoWallMark marks[MAX_MARKS]; int nmarks;
    int bad_format;
} Ctx;

static void post_cmd(void *h, const EchoCmd *c, int64_t now)
{
    (void)now;
    Ctx *x = h;
    echo_ring_push(&x->mixer->ring, c);
}

static void push_audio(void *h, const float *fr, int count, int64_t now)
{
    (void)now;
    Ctx *x = h;
    SDL_PutAudioStreamData(x->stream, fr, count * ECHO_CHANNELS * (int)sizeof(float));
}

/* Audio thread: SDL asks for more data; the mixer renders exactly that much. */
static void SDLCALL audio_cb(void *ud, SDL_AudioStream *st, int additional, int total)
{
    (void)total;
    Ctx *x = ud;
    int frames = additional / (ECHO_CHANNELS * (int)sizeof(float));
    while (frames > 0) {
        int n = frames < x->tmp_frames ? frames : x->tmp_frames;
        echo_mixer_render(x->mixer, x->tmp, n, (int64_t)SDL_GetTicksNS());
        SDL_PutAudioStreamData(st, x->tmp, n * ECHO_CHANNELS * (int)sizeof(float));
        frames -= n;
    }
}

/* Device thread: called with the final buffer right before the driver plays it. */
static void SDLCALL postmix_cb(void *ud, const SDL_AudioSpec *spec, float *buf, int buflen)
{
    Ctx *x = ud;
    if (spec->channels != ECHO_CHANNELS || spec->freq != ECHO_OUT_RATE) x->bad_format = 1;
    int frames = buflen / (int)(sizeof(float) * spec->channels);
    if (x->nmarks < MAX_MARKS)
        x->marks[x->nmarks++] = (EchoWallMark){x->dev_frames, (int64_t)SDL_GetTicksNS()};
    fwrite(buf, 1, (size_t)buflen, x->cap);
    x->dev_frames += frames;
}

int main(int argc, char **argv)
{
    if (argc != 4) { fprintf(stderr, "usage: %s <strategy> <fps> <outdir>\n", argv[0]); return 2; }
    int strat = echo_strategy_from_name(argv[1]);
    int fps = atoi(argv[2]);
    const char *dir = argv[3];
    if (strat < 0 || fps <= 0) { fprintf(stderr, "bad args\n"); return 2; }
    echo_mkdir_p(dir);

    if (!SDL_Init(SDL_INIT_AUDIO)) { fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }

    static EchoSample snd[SND_COUNT];
    echo_make_sounds(snd);
    static EchoMixer mixer, push_mixer;
    const int64_t latency = 2 * ECHO_SPT;
    echo_mixer_init(&mixer, strat, snd, SND_COUNT, latency);
    echo_mixer_init(&push_mixer, STRAT_IMMEDIATE, snd, SND_COUNT, 0);

    static Ctx x;
    x.mixer = &mixer;
    x.tmp_frames = 4096;
    x.tmp = calloc((size_t)x.tmp_frames * ECHO_CHANNELS, sizeof(float));
    char path[1200];
    snprintf(path, sizeof(path), "%s/out.f32", dir);
    x.cap = fopen(path, "wb");

    SDL_AudioSpec spec = { SDL_AUDIO_F32, ECHO_CHANNELS, ECHO_OUT_RATE };
    x.stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec,
                                         strat == STRAT_PUSH ? NULL : audio_cb, &x);
    if (!x.stream) { fprintf(stderr, "open: %s\n", SDL_GetError()); return 1; }
    SDL_AudioDeviceID dev = SDL_GetAudioStreamDevice(x.stream);
    int dev_sample_frames = 0;
    SDL_GetAudioDeviceFormat(dev, &x.devspec, &dev_sample_frames);
    SDL_SetAudioPostmixCallback(dev, postmix_cb, &x);

    static EchoGame g;
    echo_game_init(&g, strat, fps);
    g.post = post_cmd; g.post_h = &x;
    g.push_mixer = &push_mixer; g.push = push_audio; g.push_h = &x;

    SDL_ResumeAudioStreamDevice(x.stream);

    int64_t next = (int64_t)SDL_GetTicksNS(), done_at = -1, max_queued = 0;
    for (;;) {
        int64_t now = (int64_t)SDL_GetTicksNS();
        if (done_at < 0) {
            int64_t stall = echo_game_frame(&g, now);
            if (echo_game_done(&g)) done_at = now;
            if (stall) SDL_DelayPrecise((Uint64)stall);    /* scripted render stall */
        } else if (now > done_at + 600000000LL) {
            break;
        }
        if (strat == STRAT_PUSH) {
            int q = SDL_GetAudioStreamQueued(x.stream);
            if (q > max_queued) max_queued = q;
        }
        next += g.frame_ns;
        int64_t after = (int64_t)SDL_GetTicksNS();
        if (next < after) next = after;                   /* no frame catch-up */
        else SDL_DelayPrecise((Uint64)(next - after));
    }
    SDL_DestroyAudioStream(x.stream);                     /* stops the callbacks */
    const char *drv = SDL_GetCurrentAudioDriver();
    char meta[768];
    snprintf(meta, sizeof(meta),
             "\"harness\": \"sdl\", \"source\": \"SDL3 %d.%d.%d, driver '%s'\", "
             "\"device_freq\": %d, \"device_channels\": %d, \"device_sample_frames\": %d, "
             "\"bad_format\": %d, \"push_max_queued_bytes\": %lld, \"rate\": %d, \"channels\": %d",
             SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION, drv ? drv : "?",
             x.devspec.freq, x.devspec.channels, dev_sample_frames, x.bad_format,
             (long long)max_queued, ECHO_OUT_RATE, ECHO_CHANNELS);
    fclose(x.cap);
    echo_write_logs(dir, &g, strat == STRAT_PUSH ? &push_mixer : &mixer, x.marks, x.nmarks, meta);
    SDL_Quit();
    return 0;
}
