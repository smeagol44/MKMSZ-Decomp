/* Echo I timing experiment: a deliberately small voice mixer.
 *
 * Original test code for the Absolute Zero audio research (Operation Echo I).
 * It plays only generated test signals. No game data is read.
 *
 * Output is 4 interleaved float channels at ECHO_OUT_RATE:
 *   ch0  audible mix of the test sounds
 *   ch1  marker: one sample of value (event_id + 1) / 1024 at the exact
 *        output frame where a voice starts. Used by the analysis.
 *   ch2  pitch probe voices only (isolated, for frequency measurement)
 *   ch3  unused (zero)
 */
#ifndef ECHO_MIXER_H
#define ECHO_MIXER_H

#include <stdint.h>
#include <stdatomic.h>

#define ECHO_OUT_RATE      48000
#define ECHO_CHANNELS      8
#define ECHO_MARK_LANE0    2
#define ECHO_SIM_HZ        30
#define ECHO_SPT           (ECHO_OUT_RATE / ECHO_SIM_HZ)   /* samples per sim tick = 1600 */
#define ECHO_MAX_VOICES    64
#define ECHO_RING_SIZE     4096                             /* power of two */
#define ECHO_MAX_LOG       4096
#define ECHO_CLOCK_POINTS  256

typedef enum {
    STRAT_IMMEDIATE = 0,   /* "play now": voice starts at the next mixed block */
    STRAT_PUSH,            /* game thread mixes one tick of audio and queues it */
    STRAT_STAMPED_FIXED,   /* tick-stamped, one anchor at start, never corrected */
    STRAT_STAMPED_ANCHOR,  /* tick-stamped, re-anchored by the sim at discontinuities */
    STRAT_STAMPED_CLOCK,   /* stamped with the tick's sim-timeline wall time, mapped
                              to output frames through a fitted audio-clock model */
    STRAT_COUNT
} EchoStrategy;

const char *echo_strategy_name(EchoStrategy s);
int echo_strategy_from_name(const char *name);

typedef struct {
    const int16_t *pcm;
    uint32_t len;
    uint32_t rate;     /* source sample rate, e.g. 22050 like many N64 titles */
} EchoSample;

typedef enum {
    CMD_PLAY = 1,      /* start a sound stamped with the sim tick that caused it */
    CMD_TICK,          /* the sim finished tick N (used for drift estimation) */
    CMD_ANCHOR,        /* timeline discontinuity: sim position is now `simpos` */
    CMD_PAUSE,         /* wall_ns: sim-timeline time of the pause (stamped strategies) */
    CMD_RESUME         /* wall_ns: wall time the sim resumed */
} EchoCmdType;

typedef struct {
    uint8_t type;
    uint8_t sound;
    uint8_t probe;     /* 1: route to the pitch probe channel */
    uint8_t pad;
    int32_t tick;
    int32_t id;
    float pitch;       /* playback ratio on top of the rate conversion */
    int64_t simpos;    /* CMD_ANCHOR: sim position in output samples */
    int64_t wall_ns;   /* CMD_PLAY/CMD_TICK: wall time of this tick on the sim timeline */
} EchoCmd;

/* Single producer (game thread) / single consumer (audio thread) ring. */
typedef struct {
    EchoCmd buf[ECHO_RING_SIZE];
    _Atomic uint32_t head;  /* written by producer */
    _Atomic uint32_t tail;  /* written by consumer */
} EchoRing;

int echo_ring_push(EchoRing *r, const EchoCmd *c);
int echo_ring_pop(EchoRing *r, EchoCmd *c);

typedef struct {
    int active;
    const EchoSample *s;
    double pos;
    double step;
    float gain;
    int channel;
    int64_t start;     /* absolute output frame where the voice begins */
    int32_t id;
} EchoVoice;

typedef struct {
    int32_t id;
    int32_t tick;
    int64_t arrival;   /* first frame of the block in which the command was seen */
    int64_t target;    /* stamped target frame (-1 for unstamped strategies) */
    int64_t start;     /* frame where the voice actually starts */
} EchoPlayLog;

typedef struct {
    EchoStrategy strat;
    const EchoSample *sounds;
    int nsounds;
    EchoRing ring;
    EchoVoice v[ECHO_MAX_VOICES];
    int64_t frames_done;      /* audio clock: frames rendered so far */
    int64_t latency;          /* stamped: frames between "sim now" and playback */
    int64_t offset;           /* stamped: target = tick*SPT + offset */
    int anchored;
    int paused;
    int64_t pause_at, resume_at;  /* STAMPED_CLOCK: pause/resume on exact frames (-1: none) */
    /* audio clock model (STAMPED_CLOCK): least-squares fit of output frame
     * against wall time over the last ECHO_CLOCK_POINTS render calls */
    int64_t clk_w[ECHO_CLOCK_POINTS];
    int64_t clk_f[ECHO_CLOCK_POINTS];
    int clk_n, clk_i;
    double clk_slope;         /* frames per ns */
    double clk_icept;         /* frame at wall time clk_w0 */
    int64_t clk_w0;
    int64_t latency_ns;
    /* logs (filled on the audio thread, read after it stops) */
    EchoPlayLog plays[ECHO_MAX_LOG];
    int nplays;
    int late_count;
    int64_t late_frames_max;
    int voice_steals;
    int anchors;
} EchoMixer;

void echo_mixer_init(EchoMixer *m, EchoStrategy strat, const EchoSample *sounds,
                     int nsounds, int64_t latency_frames);
/* Render `frames` frames of ECHO_CHANNELS-channel float audio. Drains the
 * command ring first, so commands posted before this call act on this block.
 * `now_ns` is the wall clock (same clock the game uses) at this call. */
void echo_mixer_render(EchoMixer *m, float *out, int frames, int64_t now_ns);
/* Measured audio clock rate in frames per second (STAMPED_CLOCK), 0 if unknown. */
double echo_mixer_clock_rate(const EchoMixer *m);

/* Test sound bank (generated, original). */
enum { SND_CLICK = 0, SND_TONE_A, SND_TONE_B, SND_TONE_C, SND_PROBE, SND_COUNT };
void echo_make_sounds(EchoSample out[SND_COUNT]);

#endif
