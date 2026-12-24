#ifndef BYWARD_MIXER_H
#define BYWARD_MIXER_H
#include <stdbool.h>
#include <byward/wess.h>

/* Plays what a simulation asks for on the output device.
 *
 * One producer (the simulation), one consumer (SDL's audio thread). Commands
 * carry the bytes that were live when they were posted, never pointers into
 * the machine. A command of step N sounds a fixed lead after that step,
 * however unevenly the host ran. */
typedef enum {
    SOUND_PLAY,
    SOUND_STOP,
    SOUND_ALL,
    SOUND_TAG,
    SOUND_UPDATE,
    SOUND_MUSIC_GAIN,
    SOUND_EFFECT_GAIN
} SoundKind;
typedef struct {
    SoundKind kind;
    unsigned step;
    int event, tag;
    WessTrackParams params;
} Sound;
typedef void (*SoundSink)(void *context, const Sound *sound);

typedef struct {
    const uint8_t *image; /* kept by the caller while the mixer is open */
    size_t size;
    const WessLayout *layout;
    unsigned hz;   /* simulation steps per second */
    int music_tag; /* what the game tags its music with, for the counts */
    bool offline;  /* no device: mixer_drain renders */
} MixerConfig;
typedef struct Mixer Mixer;
Mixer *mixer_open(const MixerConfig *config);
void mixer_close(Mixer *m);
/* The four below accept NULL, a mixer that could not be opened. */
void mixer_pause(Mixer *m, bool pause);
void mixer_volume(Mixer *m, unsigned percent);
/* Silence everything and start again at step zero. */
bool mixer_reset(Mixer *m);
/* Offline only: render up to `step`, or with `finish` until every command
 * posted for it has been applied. */
void mixer_drain(Mixer *m, unsigned step, bool finish);
/* A SoundSink. The context is the mixer. */
void mixer_post(void *mixer, const Sound *command);

typedef struct {
    unsigned music, effects, controls, starts, peak; /* what was asked for and heard */
    /* Commands lost to a full queue, applied late, and by how many blocks at
     * worst. Jumps of the output clock, and the largest. */
    unsigned dropped, delayed, worst, retimed, trim;
    unsigned pending;
    bool failed;
} MixerStats;
MixerStats mixer_stats(Mixer *m);
#endif
