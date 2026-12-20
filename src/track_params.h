#include "sequence.h"

enum {
    TRACK_PARAM_LEVEL = 0x001,
    TRACK_PARAM_PAN = 0x002,
    TRACK_PARAM_PATCH = 0x004,
    TRACK_PARAM_BEND = 0x008,
    TRACK_PARAM_SELECTOR = 0x010,
    TRACK_PARAM_TEMPO = 0x020,
    TRACK_PARAM_LIMIT = 0x040,
    TRACK_PARAM_LOOP = 0x080,
    TRACK_PARAM_CONTROL15 = 0x100
};

/* The same 20-byte payload as StageSound. The selector controls
 * field access here, not how many bytes the queue copies. */
typedef struct {
    unsigned flags;
    unsigned char level, pan;
    short patch, pitchBend;
    unsigned char selector, control15;
    unsigned short tempo;
    unsigned char padE[2];
    unsigned offset;
} TrackParams;

typedef void (*TrackChange)(SequenceTrack *, int);
extern void wess_with_track_command(SequenceTrack *, int, TrackChange);
extern void func_80082B7C(SequenceTrack *, TrackParams *);
extern void wess_read_track_params(SequenceTrack *, TrackParams *);
extern int wess_tick_rate(void), wess_compute_track_step(short, short, short);
extern SequenceSlot *wess_find_reserved_slot(int handle);
extern SequenceTrack *wess_find_reserved_track(int handle, int index);
extern void wess_apply_patch_command(SequenceTrack *, int);
extern void wess_apply_bend_command(SequenceTrack *, int);
extern void wess_apply_level_command(SequenceTrack *, int);
extern void wess_apply_pan_command(SequenceTrack *, int);
extern void func_80080ADC(SequenceTrack *, TrackParams *);
extern void wess_apply_tag_update(int, TrackParams *);
extern void wess_queue_track_change(int, int, int, TrackChange);
