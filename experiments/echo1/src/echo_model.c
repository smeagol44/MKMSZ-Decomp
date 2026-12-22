/* Echo I: offline timing model.
 *
 * Runs the real mixer and game-loop code against a VIRTUAL clock: frames,
 * stalls and audio-device callbacks happen at computed times, nothing sleeps,
 * and no audio device or SDL is involved. Results from this program are
 * "offline model output", not device measurements.
 *
 * usage: echo_model <strategy> <fps> <device_ppm> <outdir>
 */
#include "echo_game.h"
#include "echo_io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEV_FRAMES 480                        /* device block: 10 ms at 48 kHz */
#define MAX_PENDING 8192
#define FIFO_FRAMES (ECHO_OUT_RATE * 4)

typedef struct { EchoCmd c; int64_t t; } Pending;

typedef struct {
    EchoMixer *mixer;                      /* audio-thread mixer (callback strategies) */
    Pending pend[MAX_PENDING]; int npend;  /* commands "in flight" to the audio thread */
    float *fifo; int64_t fifo_w, fifo_r;   /* PUSH: queued audio */
    int64_t underrun_frames;
} Model;

static void model_post(void *h, const EchoCmd *c, int64_t now)
{
    Model *md = h;
    if (md->npend < MAX_PENDING) md->pend[md->npend++] = (Pending){*c, now};
}

static void model_push(void *h, const float *fr, int count, int64_t now)
{
    (void)now;
    Model *md = h;
    for (int i = 0; i < count * ECHO_CHANNELS; i++)
        md->fifo[(md->fifo_w * ECHO_CHANNELS + i) % ((int64_t)FIFO_FRAMES * ECHO_CHANNELS)] = fr[i];
    md->fifo_w += count;
}

int main(int argc, char **argv)
{
    if (argc != 5) { fprintf(stderr, "usage: %s <strategy> <fps> <ppm> <outdir>\n", argv[0]); return 2; }
    int strat = echo_strategy_from_name(argv[1]);
    int fps = atoi(argv[2]);
    double ppm = atof(argv[3]);
    const char *dir = argv[4];
    if (strat < 0 || fps <= 0) { fprintf(stderr, "bad args\n"); return 2; }
    echo_mkdir_p(dir);

    static EchoSample snd[SND_COUNT];
    echo_make_sounds(snd);
    static EchoMixer mixer;          /* stamped/immediate: lives on the "audio thread" */
    static EchoMixer push_mixer;     /* push: lives on the game thread */
    const int64_t latency = 2 * ECHO_SPT;   /* 66.7 ms, same as push pre-roll */
    echo_mixer_init(&mixer, strat, snd, SND_COUNT, latency);
    echo_mixer_init(&push_mixer, STRAT_IMMEDIATE, snd, SND_COUNT, 0);

    static Model md;
    md.mixer = &mixer;
    md.fifo = calloc((size_t)FIFO_FRAMES * ECHO_CHANNELS, sizeof(float));

    static EchoGame g;
    echo_game_init(&g, strat, fps);
    g.post = model_post; g.post_h = &md;
    g.push_mixer = &push_mixer; g.push = model_push; g.push_h = &md;

    char path[1200];
    snprintf(path, sizeof(path), "%s/out.f32", dir);
    FILE *out = fopen(path, "wb");
    static EchoWallMark marks[4096]; int nmarks = 0;
    static float block[DEV_FRAMES * ECHO_CHANNELS];

    const int64_t T0 = 1000000000LL;                         /* arbitrary epoch */
    const double period_ns = (double)DEV_FRAMES / ECHO_OUT_RATE * 1e9 * (1.0 + ppm * 1e-6);
    int64_t t_frame = T0, done_at = -1;
    int64_t cb_index = 0;
    uint64_t rng = 0x9E3779B97F4A7C15ULL;
    const char *je = getenv("ECHO_JITTER");
    const double jitter = je ? atof(je) : 0.0;
    for (;;) {
        int64_t t_cb = T0 + (int64_t)(cb_index * period_ns);
        if (t_frame <= t_cb && done_at < 0) {
            int64_t stall = echo_game_frame(&g, t_frame);
            if (echo_game_done(&g)) done_at = t_frame;
            /* optional frame-time jitter (env ECHO_JITTER, e.g. 0.3 = +/-30%) */
            rng = rng * 6364136223846793005ULL + 1442695040888963407ULL;
            double u = ((double)(rng >> 11) / 9007199254740992.0) * 2.0 - 1.0;
            t_frame += (int64_t)(g.frame_ns * (1.0 + jitter * u)) + stall;
            continue;
        }
        if (done_at >= 0 && t_cb > done_at + 600000000LL) break;
        /* device callback at t_cb: deliver commands posted before now */
        int k = 0;
        for (int i = 0; i < md.npend; i++) {
            if (md.pend[i].t <= t_cb) echo_ring_push(&mixer.ring, &md.pend[i].c);
            else md.pend[k++] = md.pend[i];
        }
        md.npend = k;
        if (nmarks < 4096) marks[nmarks++] = (EchoWallMark){cb_index * DEV_FRAMES, t_cb};
        if (strat == STRAT_PUSH) {
            for (int f = 0; f < DEV_FRAMES; f++) {
                for (int c = 0; c < ECHO_CHANNELS; c++) {
                    float v = 0.0f;
                    if (md.fifo_r < md.fifo_w)
                        v = md.fifo[(md.fifo_r * ECHO_CHANNELS + c) % ((int64_t)FIFO_FRAMES * ECHO_CHANNELS)];
                    block[f * ECHO_CHANNELS + c] = v;
                }
                if (md.fifo_r < md.fifo_w) md.fifo_r++; else md.underrun_frames++;
            }
        } else {
            echo_mixer_render(&mixer, block, DEV_FRAMES, t_cb);
        }
        fwrite(block, sizeof(float), DEV_FRAMES * ECHO_CHANNELS, out);
        cb_index++;
    }
    fclose(out);
    g.t0 = T0;
    char meta[512];
    snprintf(meta, sizeof(meta),
             "\"harness\": \"model\", \"source\": \"offline virtual-clock model\", "
             "\"device_ppm\": %.1f, \"frame_jitter\": %.2f, \"device_block_frames\": %d, \"underrun_frames\": %lld, "
             "\"rate\": %d, \"channels\": %d",
             ppm, jitter, DEV_FRAMES, (long long)md.underrun_frames, ECHO_OUT_RATE, ECHO_CHANNELS);
    echo_write_logs(dir, &g, strat == STRAT_PUSH ? &push_mixer : &mixer, marks, nmarks, meta);
    return 0;
}
