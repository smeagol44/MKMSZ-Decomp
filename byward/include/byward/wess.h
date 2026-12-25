#ifndef BYWARD_WESS_H
#define BYWARD_WESS_H
/* WESS, the sound driver of Midway's N64 games, on the host.
 *
 * Three layers mirror the original resident driver. The bank reader turns
 * the big-endian SN64 control module and SSEQ event table of a locally
 * supplied image into native arrays. The sequencer reproduces the WESS
 * N64 driver above the synthesizer interface, emitting exactly the calls
 * the stock code makes. The synthesizer replaces libultra's software
 * synthesizer and the RSP with a host renderer. No cartridge data is
 * compiled into this library. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define WESS_VOICES 32
#define WESS_TRACKS 40
#define WESS_SLOTS 26 /* the driver configuration of MKMSZ (800A8017) */
#define WESS_SLOT_TRACKS 16 /* indexCount, the most tracks in one event */
#define WESS_TICK_USEC 8333    /* audio_wess_player_callback return value */
#define WESS_OUTPUT_RATE 22047 /* NTSC osAiSetFrequency(22050) result */

/* ---- Bank ---------------------------------------------------------------- */

typedef struct { uint8_t count; int16_t first; } WessPatch;

typedef struct {
    uint8_t priority, level;
    int8_t pan;
    uint8_t key;
    int8_t fine;
    uint8_t low, high;
    int8_t bend_down, bend_up;
    int16_t wave;
    uint16_t attack_ms, decay_ms, release_ms;
    uint8_t attack_level, decay_level;
} WessSubpatch;

typedef struct {
    uint32_t offset, length; /* bytes, relative to the sample block */
    uint8_t kind;            /* 0 VADPCM; 1 plain 16-bit samples, which no cartridge has */
    int32_t tuning_cents;
    int32_t loop;            /* loop record or -1 */
} WessWave;

typedef struct { uint32_t start, end, count; int16_t state[16]; } WessLoop;
typedef struct { int32_t order, predictors; int16_t coef[128]; } WessBook;

typedef struct {
    uint8_t kind, control15;
    int16_t patch, pitch_bend;
    uint8_t level, pan, field8, mask;
    int16_t pulses_per_beat, tempo, label_count;
    uint32_t length;
    const uint32_t *labels; /* native order, offsets from stream */
    const uint8_t *stream;  /* points into the image, byte oriented */
} WessTrackData;

typedef struct { uint16_t track_count; WessTrackData *tracks; } WessEvent;

/* A game's own sound descriptor: a sequence with level, pan and bend
 * overrides plus random spread (wess_play_sfx). */
typedef struct { uint16_t sequence; uint8_t level; uint16_t level_range, base_bend, bend_range; } WessSfx;

/* Where a cartridge image keeps its bank. Byte offsets in the image. */
typedef struct {
    uint32_t module;   /* SN64 control module, followed by its SSEQ table */
    uint32_t samples;  /* waveform block */
    uint32_t pan_gain; /* 128 halfwords, equal power */
    uint32_t sfx;      /* sound descriptors of 10 bytes, */
    unsigned sfx_count; /* or none */
    uint32_t events;   /* address in the console's memory of the loaded events */
} WessLayout;

typedef struct {
    int patch_count, subpatch_count, wave_count, loop_count, book_count, event_count;
    WessPatch *patches;
    WessSubpatch *subpatches;
    WessWave *waves;
    WessLoop *loops;
    WessBook *books;
    WessEvent *events;
    uint32_t *label_store;
    /* The events as the stock loader leaves them in memory. A track that is
     * resumed after its end reads on into whatever follows it there. */
    uint8_t *memory;
    size_t memory_size;
    const uint8_t *samples;
    size_t sample_size;
    int16_t pan_gain[128];
    WessSfx *sfx;
    unsigned sfx_count;
} WessBank;

/* The reader is not a validated interface for arbitrary input: verify the
 * image by its digest before loading. The layout checks guard against
 * mistakes, not against hostile files. */
int wess_bank_load(WessBank *bank, const uint8_t *image, size_t size, const WessLayout *layout, char *error,
                   size_t length);
void wess_bank_free(WessBank *bank);

/* ---- VADPCM ------------------------------------------------------------- */

/* Decode a whole waveform to 16-bit PCM. Returns the sample count (16 per
 * nine-byte frame of VADPCM) or -1. The caller frees *out. */
int wess_decode_wave(const WessBank *bank, int wave, int16_t **out);
/* One nine-byte frame. history holds sample[-2] and sample[-1]. */
void wess_vadpcm_frame(const WessBook *book, const uint8_t frame[9], int16_t history[2], int16_t out[16]);

/* ---- Synthesizer interface ------------------------------------------- */

/* The calls the stock driver makes into the synthesizer, in order, with
 * the stock argument values. Voice is the WESS voice index. */
typedef enum {
    WESS_OP_ALLOCATE, WESS_OP_START, WESS_OP_RATE, WESS_OP_RAMP,
    WESS_OP_STOP, WESS_OP_RELEASE, WESS_OP_PRIORITY, WESS_OP_CONTROL
} WessOpKind;

typedef struct {
    WessOpKind kind;
    int voice;
    int wave;        /* START */
    float rate;      /* START, RATE */
    int level;       /* START (unsigned short), RAMP (short) */
    int pan;         /* START */
    int control15;   /* START */
    int usec;        /* START attack, RAMP duration */
    int value;       /* ALLOCATE priority, PRIORITY, CONTROL byte */
    int kind_of_track; /* START: WESS_EFFECT or WESS_MUSIC, for the host's own levels */
} WessOp;

typedef void (*WessOpSink)(void *context, unsigned tick, const WessOp *op);

/* ---- Sequencer ----------------------------------------------------------- */

enum { WESS_EFFECT = 0, WESS_MUSIC = 1 }; /* WessTrackData.kind */

typedef struct {
    unsigned active : 1, stopped : 1, deferCleanup : 1, hasLimit : 1, loop : 1;
    unsigned skipAdvance : 1, releaseOnKeyUp : 1, reserved : 1;
    uint8_t index, slot, kind, control15, level, pan, mask, voiceCount;
    int16_t patch, pitchBend, pulsesPerBeat, tempo, labelCount;
    uint32_t delta, fraction, elapsed, position, limit;
    int32_t step;
    const WessTrackData *data;
    const uint8_t *command;
    const uint8_t *returns[8]; /* the stock return stack has zero words */
    int depth;
    uint8_t gates[16], counters[16];
} WessTrack;

typedef struct {
    unsigned active : 1, releasing : 1, attacking : 1;
    uint8_t index, track, priority, key, velocity, pendingRelease;
    const WessSubpatch *subpatch;
    int wave;
    uint32_t time;
} WessVoice;

typedef struct {
    unsigned active : 1, playing : 1; /* playing: the driver's status byte */
    unsigned stopPending : 1, pausePending : 1, resumePending : 1;
    int16_t event;
    uint8_t trackCount, running;
    int tag;
    uint8_t indices[WESS_SLOT_TRACKS];
} WessSlot;

/* The overrides read by wess_initialize_track (8007E90C), TrackParams. */
enum {
    WESS_PARAM_LEVEL = 0x001, WESS_PARAM_PAN = 0x002, WESS_PARAM_PATCH = 0x004, WESS_PARAM_BEND = 0x008,
    WESS_PARAM_SELECTOR = 0x010, WESS_PARAM_TEMPO = 0x020, WESS_PARAM_LIMIT = 0x040,
    WESS_PARAM_LOOP = 0x080, WESS_PARAM_CONTROL15 = 0x100
};
typedef struct {
    unsigned flags;
    uint8_t level, pan;
    int16_t patch, pitch_bend;
    uint8_t selector, control15;
    uint16_t tempo;
    uint32_t offset;
} WessTrackParams;

/* What the game asks of sounds that already play. As in the stock driver
 * these wait for the next tick, while a play claims its slot at once. */
typedef enum {
    WESS_STOP_ALL, WESS_STOP_EVENT, WESS_STOP_TAG, WESS_PAUSE_ALL, WESS_RESUME_ALL,
    WESS_PAUSE_EVENT, WESS_RESUME_EVENT, WESS_UPDATE_TAG, WESS_EFFECT_LEVEL, WESS_MUSIC_LEVEL
} WessRequestKind;
typedef struct {
    WessRequestKind kind;
    int id;
    WessTrackParams params;
} WessRequest;
/* A note that a pause cut off, to be struck again on resuming. */
typedef struct {
    int16_t event;
    uint8_t track, key, velocity;
    const WessSubpatch *subpatch; /* NULL once it sounds again */
} WessNote;
enum { WESS_REQUESTS = 64 }; /* waiting at most, the stock queue holds more */

typedef struct {
    const WessBank *bank;
    WessOpSink sink;
    void *context;
    unsigned tick;
    uint32_t ticks, fraction, elapsed_ms;
    uint8_t master_sfx, master_music, stereo, decay_enabled;
    int mute_ms;
    int activeSlots, activeTracks, activeVoices;
    WessSlot slots[WESS_SLOTS];
    WessTrack tracks[WESS_TRACKS];
    WessVoice voices[WESS_VOICES];
    WessRequest requests[WESS_REQUESTS];
    unsigned waiting, lost; /* requests queued, and refused for want of room */
    WessNote notes[WESS_VOICES];
    int noteCount;
    bool capturing;
} WessSequencer;

void wess_sequencer_init(WessSequencer *seq, const WessBank *bank, WessOpSink sink, void *context);
/* Returns the one-based slot handle or 0, like wess_claim_slot. */
int wess_play(WessSequencer *seq, int event, int tag);
int wess_play_with_params(WessSequencer *seq, int event, int tag, const WessTrackParams *params);
/* sfx_play_panned: the caller supplies the two random spreads, each in
 * 1-N..N for a positive descriptor limit N and zero otherwise, from its
 * own deterministic generator. */
int wess_play_sfx(WessSequencer *seq, int sfx, int tag, int pan, int level_spread, int bend_spread);
/* params is for WESS_UPDATE_TAG, and its level for the two level kinds. */
void wess_request(WessSequencer *seq, WessRequestKind kind, int id, const WessTrackParams *params);
/* What the game reads back: 0 no such event, 1 silent, 2 paused or fading
 * out, 3 playing (wess_event_status 8007EFA0, wess_tag_status 80080F4C). */
int wess_event_status(const WessSequencer *seq, int event);
int wess_tag_status(const WessSequencer *seq, int tag);
/* One call of audio_wess_player_callback (8333 microseconds). */
void wess_tick(WessSequencer *seq);
int wess_busy(const WessSequencer *seq);

/* ---- Synthesizer ------------------------------------------------------- */

typedef struct {
    int active, wave, music;
    const int16_t *pcm;
    int length, loop_start, loop_end;
    uint32_t loop_count, loops_done;
    int64_t position;             /* next source sample */
    uint32_t phase;               /* 1/32768 between position-1 and position */
    int ramp_samples;             /* samples since the mixer last reloaded levels */
    float rate;
    int level, pan, mixA, mixB, elapsed, duration;
    float levelA, levelB;
    int targetA, targetB, wholeA, fractionA, wholeB, fractionB;
    int resetMix;
} WessSynthVoice;

typedef struct {
    const WessBank *bank;
    int output_rate, tick_samples;
    int16_t **pcm; /* decoded waves, lazily */
    int *pcm_length;
    WessSynthVoice voices[WESS_VOICES];
    float effect_gain, music_gain; /* the player's levels, 1 by default */
} WessSynth;

int wess_synth_init(WessSynth *synth, const WessBank *bank, int output_rate);
/* Decode every waveform now. Call it before real-time use: otherwise the
 * first start of a waveform allocates and decodes inside wess_synth_apply. */
int wess_synth_prepare(WessSynth *synth);
void wess_synth_free(WessSynth *synth);
void wess_synth_apply(WessSynth *synth, const WessOp *op);
/* Mix frames of interleaved stereo at output_rate, adding to out. */
void wess_synth_render(WessSynth *synth, float *out, int frames);
/* One effect from the middle, rendered ahead at WESS_OUTPUT_RATE as frames of
 * interleaved stereo, to be released with free(). At most four seconds. NULL
 * if the bank has no such effect. */
int16_t *wess_clip(const WessBank *bank, int sfx, size_t *frames);

/* ---- Demonstration output -------------------------------------------- */
/* Zero if path already exists. The writer never replaces a file. */
int wess_output_available(const char *path);
int wess_write_wav(const char *path, const int16_t *pcm, size_t frames, int rate);

/* ---- Arithmetic of the original driver ------------------------------- */
/* Read a variable-length delta of at most `size` bytes. Returns its length,
 * or zero if it does not end there. */
size_t wess_delta(const uint8_t *stream, size_t size, uint32_t *delta);
int wess_track_step(int16_t ticks_per_second, int16_t pulses_per_beat, int16_t beats_per_minute);
float wess_pitch_ratio(int cents);
int wess_samples_for_usec(int output_rate, int usec);
int wess_aligned_samples_for_usec(int output_rate, int usec);
/* A volume ramp as a 16.16 factor per eight samples, and a level after
 * `samples` of it. */
int16_t wess_ramp_rate(double level, double target, int samples, uint16_t *fraction);
float wess_ramp_level(float level, int samples, int whole, int fraction);

#endif
