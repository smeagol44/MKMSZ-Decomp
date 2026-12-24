#ifndef BYWARD_SOUND_H
#define BYWARD_SOUND_H
#include <byward/wess.h>

/* What a simulation asks of the sound driver, by value. Two sequencers take
 * the same requests: the mixer's, which is heard, and one inside the
 * simulation, which answers the game's questions about its own sounds. The
 * answers must not depend on a device, so neither can read the other. */
typedef enum {
    SOUND_PLAY,
    SOUND_STOP, /* by event */
    SOUND_ALL,  /* stop everything */
    SOUND_TAG,  /* stop by tag */
    SOUND_UPDATE,
    SOUND_MUSIC_GAIN,
    SOUND_EFFECT_GAIN,
    SOUND_PAUSE_ALL,
    SOUND_RESUME_ALL,
    SOUND_PAUSE, /* by event */
    SOUND_RESUME,
    SOUND_STEREO /* params.level: 0 for mono, from the next note on */
} SoundKind;
typedef struct {
    SoundKind kind;
    unsigned step;
    int event, tag;
    WessTrackParams params;
} Sound;
typedef void (*SoundSink)(void *context, const Sound *sound);

enum { SOUND_BLOCK = 184 }; /* output frames per driver tick */
/* The driver tick at which simulation step `step` begins. */
static inline unsigned sound_tick(unsigned step, unsigned hz)
{
    return (unsigned)((uint64_t)step * WESS_OUTPUT_RATE / (hz * SOUND_BLOCK));
}
void sound_apply(WessSequencer *seq, const Sound *sound);
#endif
